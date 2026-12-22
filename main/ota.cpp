// NEXUSWAVE-HMI-LOCAL - see ota.hpp. NOT RUN ON A BOARD.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
#include "ota.hpp"

#include <algorithm>
#include <mutex>
#include <vector>
#include <strings.h>

#include "esp_app_desc.h"
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_partition.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "mbedtls/sha256.h"
#include "release_check.hpp"
#include "sdkconfig.h"

namespace nexuswave::ota {
namespace {

constexpr const char* TAG = "ota";
constexpr std::size_t kChunk = 4096;
constexpr const char* kAgent = "NEXUSWAVE-HMI-LOCAL";

const esp_partition_t* g_ready = nullptr;   // a verified image that has not been told to start
std::mutex g_one;                           // two installs would write the same slot

std::string to_hex(const unsigned char* bytes, std::size_t size) {
    static constexpr char kDigits[] = "0123456789abcdef";
    std::string out;
    for (std::size_t i = 0; i < size; ++i) {
        out += kDigits[bytes[i] >> 4];
        out += kDigits[bytes[i] & 15];
    }
    return out;
}

// The write of one image into the slot that does not run.
class Slot {
public:
    ~Slot() { abort(); }

    std::string open(const Signature& signature, std::size_t length) {
        g_ready = nullptr;
        signature_ = signature;
        target_ = esp_ota_get_next_update_partition(nullptr);
        if (target_ == nullptr) return "no_slot";
        if (length > target_->size) return "too_big";
        // each part of the slot is erased just before it is written: all of it at once keeps the flash busy for long
        if (esp_ota_begin(target_, OTA_WITH_SEQUENTIAL_WRITES, &handle_) != ESP_OK) return "ota_begin";
        writing_ = true;
        mbedtls_sha256_init(&sha_);
        mbedtls_sha256_starts(&sha_, 0);
        return "";
    }

    std::string write(const char* data, std::size_t size) {
        if (!writing_) return "ota_write";
        if (total_ == 0 && static_cast<unsigned char>(data[0]) != 0xE9) return "image_invalid";
        if (total_ + size > target_->size) return "too_big";
        mbedtls_sha256_update(&sha_, reinterpret_cast<const unsigned char*>(data), size);
        if (esp_ota_write(handle_, data, size) != ESP_OK) return "ota_write";
        total_ += size;
        vTaskDelay(1);   // the flash stops the caches while it works: the screen and the radio get their turn
        return "";
    }

    std::string finish() {
        if (!writing_) return "ota_write";
        if (total_ < kMinImageBytes) return "image_invalid";
        unsigned char digest[32];
        mbedtls_sha256_finish(&sha_, digest);
        mbedtls_sha256_free(&sha_);
        writing_ = false;
        if (esp_ota_end(handle_) != ESP_OK) return spoil("image_invalid");
        esp_app_desc_t description{};
        if (esp_ota_get_partition_description(target_, &description) != ESP_OK) return spoil("image_invalid");
        const std::string refusal = image_refusal(signature_, to_hex(digest, sizeof digest), description.project_name, description.version);
        if (!refusal.empty()) return spoil(refusal);
        g_ready = target_;
        return "";
    }

private:
    void abort() {
        if (!writing_) return;
        writing_ = false;
        mbedtls_sha256_free(&sha_);
        esp_ota_abort(handle_);
        spoil("");
    }

    // A refused image does not stay able to start: its first sector (the header) is erased. The slot is never the one that runs.
    std::string spoil(const std::string& reason) {
        if (esp_partition_erase_range(target_, 0, target_->erase_size) != ESP_OK) ESP_LOGE(TAG, "the refused image could not be erased");
        return reason;
    }

    Signature signature_;
    const esp_partition_t* target_ = nullptr;
    esp_ota_handle_t handle_ = 0;
    mbedtls_sha256_context sha_{};
    bool writing_ = false;
    std::size_t total_ = 0;
};

// The HTTP client gives the headers of an answer only to its event handler: the "Location" of a redirect is caught here.
esp_err_t on_header(esp_http_client_event_t* event) {
    auto* location = static_cast<std::string*>(event->user_data);
    if (location != nullptr && event->event_id == HTTP_EVENT_ON_HEADER && strcasecmp(event->header_key, "location") == 0) *location = event->header_value;
    return ESP_OK;
}

// Opens an address, following at most three redirects and only to GitHub's hosts, always with the certificate checked.
esp_http_client_handle_t open(std::string url, std::int64_t& length, std::string& failure) {
    for (int hop = 0; hop <= release::kMaxRedirects; ++hop) {
        std::string location;
        esp_http_client_config_t config{};
        config.url = url.c_str();
        config.timeout_ms = 15000;
        config.crt_bundle_attach = esp_crt_bundle_attach;
        config.disable_auto_redirect = true;
        config.event_handler = on_header;
        config.user_data = &location;
        config.buffer_size = 4096;
        config.buffer_size_tx = 4096;   // the address of a redirect of GitHub carries a long signed token
        esp_http_client_handle_t client = esp_http_client_init(&config);
        if (client == nullptr) {
            failure = "low_memory";
            return nullptr;
        }
        esp_http_client_set_header(client, "User-Agent", kAgent);
        if (esp_http_client_open(client, 0) != ESP_OK) {
            failure = "no_connect";
            esp_http_client_cleanup(client);
            return nullptr;
        }
        length = esp_http_client_fetch_headers(client);
        const int status = esp_http_client_get_status_code(client);
        esp_http_client_set_user_data(client, nullptr);   // `location` ends with this step
        if (status == 200) return client;
        esp_http_client_cleanup(client);
        if (!release::is_redirect(status)) {
            failure = status == 404 ? "missing" : "http_" + std::to_string(status);
            return nullptr;
        }
        if (!release::redirect_allowed(location)) break;
        url = location;
    }
    failure = "redirect_refused";
    return nullptr;
}

// A small text of at most `limit` bytes; `whole` false keeps only its start.
std::string fetch_text(const std::string& url, std::size_t limit, bool whole, std::string& failure) {
    std::int64_t length = 0;
    esp_http_client_handle_t client = open(url, length, failure);
    if (client == nullptr) return "";
    std::string body;
    char buffer[512];
    while (body.size() < limit) {
        const int got = esp_http_client_read(client, buffer, static_cast<int>(std::min(sizeof buffer, limit - body.size())));
        if (got < 0) failure = "cut";
        if (got <= 0) break;
        body.append(buffer, static_cast<std::size_t>(got));
    }
    if (whole && body.size() >= limit) failure = "too_big";
    esp_http_client_cleanup(client);
    return body;
}

std::string running_version() { return esp_app_get_description()->version; }

}  // namespace

std::string board() {
#if CONFIG_ESP32P4_SELECTS_REV_LESS_V3
    constexpr bool kRevision3 = false;
#else
    constexpr bool kRevision3 = true;
#endif
#if CONFIG_NW_LCD_PANEL_OLD
    constexpr bool kOldPanel = true;
#else
    constexpr bool kOldPanel = false;
#endif
    return component_of(kRevision3, kOldPanel);
}

std::string check(std::string& tag) {
    tag.clear();
    std::string failure;
    // the tag is near the start of the answer of GitHub: the notes of the release that follow are not needed
    const std::string answer = fetch_text(release::kLatestUrl, 8192, false, failure);
    if (!failure.empty()) return failure;
    const std::string latest = release::tag_of(answer);
    if (latest.empty()) return "bad_answer";
    if (semver::is_newer(latest, running_version())) tag = latest;
    return "";
}

std::string install_release(const std::string& tag, const std::function<void(int)>& percent) {
    const std::unique_lock<std::mutex> only(g_one, std::try_to_lock);
    if (!only.owns_lock()) return "busy";
    const std::string url = release::image_url(tag, board());
    std::string failure;
    const std::string signature_text = fetch_text(url + ".sig.json", kMaxSignatureBytes, true, failure);
    if (!failure.empty()) return failure;
    const Signature signature = parse_signature_file(signature_text);
    std::string refusal = signature_refusal(signature, board(), running_version());
    if (!refusal.empty()) return refusal;

    std::int64_t length = 0;
    esp_http_client_handle_t client = open(url, length, failure);
    if (client == nullptr) return failure;
    Slot slot;
    std::string error = slot.open(signature, length > 0 ? static_cast<std::size_t>(length) : 0);
    std::vector<char> chunk(kChunk);
    std::size_t total = 0;
    while (error.empty()) {
        const int got = esp_http_client_read(client, chunk.data(), static_cast<int>(chunk.size()));
        if (got < 0) error = "cut";
        if (got <= 0) break;
        error = slot.write(chunk.data(), static_cast<std::size_t>(got));
        total += static_cast<std::size_t>(got);
        if (length > 0) percent(static_cast<int>(std::min<std::int64_t>(100, static_cast<std::int64_t>(total) * 100 / length)));
    }
    if (error.empty() && !esp_http_client_is_complete_data_received(client)) error = "cut";
    esp_http_client_cleanup(client);
    if (error.empty()) error = slot.finish();
    if (error.empty()) error = activate();
    return error;
}

struct Package::Impl {
    std::unique_lock<std::mutex> only{g_one, std::try_to_lock};
    Slot slot;
    Signature signature;
};

Package::Package() : impl_(new Impl) {}
Package::~Package() = default;

std::string Package::begin(const std::string& signature_file, std::size_t length) {
    if (!impl_->only.owns_lock()) return "busy";
    impl_->signature = parse_signature_file(signature_file);
    const std::string refusal = signature_refusal(impl_->signature, board(), running_version());
    if (!refusal.empty()) return refusal;
    if (length < kMinImageBytes) return "image_invalid";
    return impl_->slot.open(impl_->signature, length);
}

std::string Package::write(const char* data, std::size_t size) { return impl_->slot.write(data, size); }
std::string Package::finish() { return impl_->slot.finish(); }
std::string Package::version() const { return impl_->signature.version; }

std::string activate() {
    if (g_ready == nullptr) return "nothing_to_install";
    const esp_partition_t* target = g_ready;
    g_ready = nullptr;
    return esp_ota_set_boot_partition(target) == ESP_OK ? "" : "ota_boot";
}

void confirm_running_image() {
    esp_ota_img_states_t state;
    if (esp_ota_get_state_partition(esp_ota_get_running_partition(), &state) == ESP_OK && state == ESP_OTA_IMG_PENDING_VERIFY) {
        ESP_LOGI(TAG, "the new image is kept");
        esp_ota_mark_app_valid_cancel_rollback();
    }
}

}  // namespace nexuswave::ota
