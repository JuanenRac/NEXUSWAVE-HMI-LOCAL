// NEXUSWAVE-HMI-LOCAL - see ota.hpp. NOT RUN ON A BOARD.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
#include "ota.hpp"

#include <algorithm>
#include <mutex>
#include <vector>
#include <strings.h>

#include "esp_app_desc.h"
#include "esp_attr.h"
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_partition.h"
#include "esp_system.h"
#include "esp_task_wdt.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "mbedtls/sha256.h"
#include "ota_pace.hpp"
#include "release_check.hpp"
#include "sdkconfig.h"
#include "update_confirm.hpp"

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

RTC_NOINIT_ATTR ota_pace::Crumb g_crumb;   // the last step of an install, kept over a restart without power loss

struct ChipHooks : ota_pace::Hooks {
    void delay_ticks(std::uint32_t ticks) override { vTaskDelay(ticks); }
    void feed() override {
        // the watchdog of this task, when it is watched; the idle tasks, which the delay lets run, serve the one of the chip
        if (esp_task_wdt_status(nullptr) == ESP_OK) esp_task_wdt_reset();
    }
    void keep(const ota_pace::Crumb& crumb) override { g_crumb = crumb; }
} g_hooks;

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
        pacer_.begin();
        mbedtls_sha256_init(&sha_);
        mbedtls_sha256_starts(&sha_, 0);
        return "";
    }

    std::string write(const char* data, std::size_t size) {
        if (!writing_) return "ota_write";
        if (total_ == 0 && static_cast<unsigned char>(data[0]) != 0xE9) return "image_invalid";
        if (total_ + size > target_->size) return "too_big";
        mbedtls_sha256_update(&sha_, reinterpret_cast<const unsigned char*>(data), size);
        pacer_.writing();
        if (esp_ota_write(handle_, data, size) != ESP_OK) return "ota_write";
        total_ += size;
        pacer_.written(size);   // the screen and the radio get their turn
        return "";
    }

    std::string finish() {
        if (!writing_) return "ota_write";
        if (total_ < kMinImageBytes) return "image_invalid";
        unsigned char digest[32];
        mbedtls_sha256_finish(&sha_, digest);
        mbedtls_sha256_free(&sha_);
        writing_ = false;
        pacer_.verifying();
        if (esp_ota_end(handle_) != ESP_OK) return spoil("image_invalid");
        esp_app_desc_t description{};
        if (esp_ota_get_partition_description(target_, &description) != ESP_OK) return spoil("image_invalid");
        const std::string refusal = image_refusal(signature_, to_hex(digest, sizeof digest), description.project_name, description.version);
        if (!refusal.empty()) return spoil(refusal);
        pacer_.ended();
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
        pacer_.ended();   // the install ended by itself: nothing to tell at the next start
        if (esp_partition_erase_range(target_, 0, target_->erase_size) != ESP_OK) ESP_LOGE(TAG, "the refused image could not be erased");
        return reason;
    }

    Signature signature_;
    const esp_partition_t* target_ = nullptr;
    esp_ota_handle_t handle_ = 0;
    mbedtls_sha256_context sha_{};
    bool writing_ = false;
    std::size_t total_ = 0;
    ota_pace::Pacer pacer_{g_hooks, CONFIG_NW_OTA_PAUSE_MS, configTICK_RATE_HZ};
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

bool judge_running_image(bool needs_address, bool has_address, std::uint32_t up_s) {
    esp_ota_img_states_t state;
    const bool pending = esp_ota_get_state_partition(esp_ota_get_running_partition(), &state) == ESP_OK && state == ESP_OTA_IMG_PENDING_VERIFY;
    switch (update_confirm::judge({pending, needs_address, has_address, up_s}, CONFIG_NW_OTA_CONFIRM_DEADLINE_S)) {
        case update_confirm::Verdict::kNothing: return true;
        case update_confirm::Verdict::kWait: return false;
        case update_confirm::Verdict::kKeep:
            ESP_LOGI(TAG, "the new image is kept");
            return esp_ota_mark_app_valid_cancel_rollback() == ESP_OK;
        case update_confirm::Verdict::kGoBack: {
            ESP_LOGE(TAG, "no address after %u s: going back to the previous image", static_cast<unsigned>(up_s));
            const esp_err_t error = esp_ota_mark_app_invalid_rollback_and_reboot();   // returns only when it could not
            ESP_LOGE(TAG, "there is no previous image to go back to (%s): this one stays", esp_err_to_name(error));
            return esp_ota_mark_app_valid_cancel_rollback() == ESP_OK;
        }
    }
    return false;
}

std::string take_trail() {
    const ota_pace::Crumb crumb = g_crumb;
    g_crumb = ota_pace::Crumb{};
    if (esp_reset_reason() == ESP_RST_POWERON) return "";   // the memory holds nothing after a power cut
    const std::string trail = ota_pace::describe(crumb);
    if (!trail.empty()) ESP_LOGW(TAG, "the last update was cut by a restart: %s", trail.c_str());
    return trail;
}

}  // namespace nexuswave::ota
