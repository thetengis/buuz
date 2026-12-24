// SPDX-License-Identifier: MIT OR Apache-2.0
#include "update_check.h"

#include <winhttp.h>

#include <string>
#include <thread>

#include "buuz.h"

namespace buuz {

namespace {

// 404 means "no public release yet": that is up to date, not an error.
UpdateResult fetch_latest(std::string* body) {
    HINTERNET session = WinHttpOpen(L"Buuz-update-check", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME,
                                    WINHTTP_NO_PROXY_BYPASS, 0);
    if (!session) return kUpdateFailed;
    WinHttpSetTimeouts(session, 8000, 8000, 8000, 8000);
    UpdateResult result = kUpdateFailed;
    HINTERNET conn = WinHttpConnect(session, L"api.github.com", INTERNET_DEFAULT_HTTPS_PORT, 0);
    HINTERNET req = conn ? WinHttpOpenRequest(conn, L"GET", L"/repos/thetengis/buuz/releases/latest", nullptr,
                                              WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE)
                         : nullptr;
    if (req && WinHttpSendRequest(req, L"Accept: application/vnd.github+json\r\n", static_cast<DWORD>(-1L),
                                  WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
        WinHttpReceiveResponse(req, nullptr)) {
        DWORD status = 0, size = sizeof(status);
        WinHttpQueryHeaders(req, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX,
                            &status, &size, WINHTTP_NO_HEADER_INDEX);
        if (status == 404) {
            result = kUpdateCurrent;
        } else if (status == 200) {
            DWORD got = 0;
            char buf[4096];
            while (body->size() < (1u << 20) && WinHttpReadData(req, buf, sizeof(buf), &got) && got > 0)
                body->append(buf, got);
            result = kUpdateNewer;  // The caller reads the tag to decide.
        }
    }
    if (req) WinHttpCloseHandle(req);
    if (conn) WinHttpCloseHandle(conn);
    WinHttpCloseHandle(session);
    return result;
}

std::wstring widen_ascii(const char* s, size_t n) { return std::wstring(s, s + n); }

}  // namespace

void update_check_async(HWND notify, UINT msg, const char* current_version) {
    const std::string current = current_version;
    std::thread([notify, msg, current] {
        std::string body;
        UpdateResult r = fetch_latest(&body);
        auto* tag = new std::wstring();
        if (r == kUpdateNewer) {
            char out[64] = {};
            size_t n = buuz_update_newer_tag(reinterpret_cast<const uint8_t*>(body.data()), body.size(),
                                             reinterpret_cast<const uint8_t*>(current.data()), current.size(),
                                             reinterpret_cast<uint8_t*>(out), sizeof(out));
            if (n > 0) *tag = widen_ascii(out, n);
            else r = kUpdateCurrent;
        }
        if (!PostMessageW(notify, msg, static_cast<WPARAM>(r), reinterpret_cast<LPARAM>(tag))) delete tag;
    }).detach();
}

}  // namespace buuz
