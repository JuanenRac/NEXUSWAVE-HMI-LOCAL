// NEXUSWAVE-HMI-LOCAL - see upload_server.hpp. The code and the package travel in clear: the code only says who may try and the signature decides what is installed.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
#include "upload_server.hpp"

#include <algorithm>
#include <utility>
#include <vector>

#include "esp_http_server.h"
#include "mbedtls/base64.h"
#include "ota.hpp"
#include "screen_text.hpp"

namespace nexuswave::upload {
namespace {

httpd_handle_t g_server = nullptr;
Hooks g_hooks;

std::string header(httpd_req_t* request, const char* name, std::size_t limit) {
    const std::size_t length = httpd_req_get_hdr_value_len(request, name);
    if (length == 0 || length > limit) return "";
    std::vector<char> value(length + 1);
    if (httpd_req_get_hdr_value_str(request, name, value.data(), value.size()) != ESP_OK) return "";
    return std::string(value.data(), length);
}

std::string from_base64(const std::string& text) {
    std::vector<unsigned char> out(kMaxSignatureBytes);
    std::size_t written = 0;
    if (mbedtls_base64_decode(out.data(), out.size(), &written, reinterpret_cast<const unsigned char*>(text.data()), text.size()) != 0) return "";
    return std::string(reinterpret_cast<const char*>(out.data()), written);
}

esp_err_t page(httpd_req_t* request) {
    const int language = g_hooks.language();
    std::string html = "<!doctype html><meta charset=\"utf-8\"><meta name=\"viewport\" content=\"width=device-width\"><title>NEXUSWAVE HMI</title>"
                       "<body style=\"font:16px sans-serif;max-width:32em;margin:2em auto;color:#0f172a;background:#f5f7f9\"><h1>NEXUSWAVE HMI</h1><p>";
    html += tr(T::kFromPackage, language);
    html += "</p><p>.bin <input type=\"file\" id=\"b\"></p><p>.sig.json <input type=\"file\" id=\"s\"></p><p>";
    html += tr(T::kCode, language);
    html += " <input id=\"c\" inputmode=\"numeric\" maxlength=\"6\"></p><button id=\"g\">";
    html += tr(T::kSend, language);
    html += "</button><pre id=\"o\"></pre><script>"
            "g.onclick=async()=>{if(!b.files[0]||!s.files[0])return;o.textContent='...';"
            "try{const sig=btoa((await s.files[0].text()).replace(/\\s+/g,''));"
            "const r=await fetch('/package',{method:'POST',body:b.files[0],headers:{'x-nexuswave-code':c.value,'x-nexuswave-signature':sig}});"
            "o.textContent=r.status+' '+await r.text()}catch(e){o.textContent=String(e)}}</script>";
    httpd_resp_set_type(request, "text/html; charset=utf-8");
    return httpd_resp_send(request, html.data(), static_cast<ssize_t>(html.size()));
}

esp_err_t answer(httpd_req_t* request, const char* status, const std::string& word) {
    httpd_resp_set_status(request, status);
    httpd_resp_set_type(request, "text/plain; charset=utf-8");
    httpd_resp_set_hdr(request, "Connection", "close");
    httpd_resp_send(request, word.data(), static_cast<ssize_t>(word.size()));
    return ESP_FAIL;   // the connection is closed: a body that was not read is not waited for
}

esp_err_t receive(httpd_req_t* request) {
    if (!g_hooks.accept(header(request, "x-nexuswave-code", 8))) return answer(request, "403 Forbidden", "wrong_code");
    const std::string signature = from_base64(header(request, "x-nexuswave-signature", 2 * kMaxSignatureBytes));
    ota::Package package;
    std::string error = package.begin(signature, request->content_len);
    if (!error.empty()) {
        g_hooks.done(error, "");
        return answer(request, "400 Bad Request", error);
    }
    std::vector<char> chunk(4096);
    std::size_t left = request->content_len;
    int waits = 0, shown = -1;
    while (left > 0 && error.empty()) {
        const int got = httpd_req_recv(request, chunk.data(), std::min(left, chunk.size()));
        if (got == HTTPD_SOCK_ERR_TIMEOUT && ++waits < 6) continue;
        if (got <= 0) {
            error = "cut";
            break;
        }
        waits = 0;
        error = package.write(chunk.data(), static_cast<std::size_t>(got));
        left -= static_cast<std::size_t>(got);
        const int percent = static_cast<int>((request->content_len - left) * 100 / request->content_len);
        if (percent != shown) g_hooks.progress(shown = percent);
    }
    if (error.empty()) error = package.finish();
    g_hooks.done(error, package.version());
    return answer(request, error.empty() ? "200 OK" : "400 Bad Request", error.empty() ? std::string("verified: confirm on the screen") : error);
}

}  // namespace

bool start(Hooks hooks) {
    stop();
    g_hooks = std::move(hooks);
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.stack_size = 10240;   // checking a signature takes several KB of frames
    config.max_open_sockets = 3;
    config.lru_purge_enable = true;
    if (httpd_start(&g_server, &config) != ESP_OK) {
        g_server = nullptr;
        return false;
    }
    httpd_uri_t get{};
    get.uri = "/";
    get.method = HTTP_GET;
    get.handler = page;
    httpd_uri_t post{};
    post.uri = "/package";
    post.method = HTTP_POST;
    post.handler = receive;
    httpd_register_uri_handler(g_server, &get);
    httpd_register_uri_handler(g_server, &post);
    return true;
}

void stop() {
    if (g_server == nullptr) return;
    httpd_stop(g_server);
    g_server = nullptr;
}

}  // namespace nexuswave::upload
