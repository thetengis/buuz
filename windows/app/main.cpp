// SPDX-License-Identifier: MIT OR Apache-2.0
// Buuz settings and onboarding app. Plain Win32, no extra runtime. It runs
// apart from the text service DLL, so it never touches the typing path.
#include <windows.h>
#include <msctf.h>
#include <shellapi.h>
#include <shlobj.h>
#include <wincodec.h>

#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "app_state.h"
#include "guids.h"
#include "strings.h"
#include "update_check.h"

using namespace buuz;

namespace {

constexpr int kWidth = 760;
constexpr int kHeight = 540;
constexpr UINT_PTR kTimerAdded = 1;
constexpr int kIdLang = 900;
constexpr int kIdPrimary = 901;
constexpr int kIdBack = 902;
constexpr int kIdSecondary = 903;
constexpr int kIdNavBase = 920;
constexpr int kIdOptionBase = 940;
constexpr int kIdTheme = 960;
constexpr int kIdRerun = 961;
constexpr int kIdFeedback = 962;
constexpr int kIdUpdate = 963;
constexpr int kIdUpdateOpen = 964;
constexpr int kIdTryEdit = 970;
constexpr UINT kMsgUpdate = WM_APP + 1;
// Keep in step with `Version` in installer/buuz.iss.
constexpr const char* kVersion = "2.0.0";

constexpr COLORREF kBlue = RGB(0x2F, 0x6F, 0xDE);  // Khadag Blue, primary action

enum Step { kWelcome, kPrivacy, kAdd, kShortcut, kTry, kTip, kDone };
enum Page { kHome, kTyping, kShortcuts, kPrivacyPage, kGeneral, kAbout, kPageCount };

struct App {
    HWND hwnd = nullptr;
    HFONT font = nullptr, font_big = nullptr, font_title = nullptr;
    HBRUSH bg = nullptr;
    AppState state;
    std::string conf;  // settings.conf text
    bool onboarding = true;
    int page = kHome;
    std::vector<HWND> controls;
    HWND add_status = nullptr, shortcut_status = nullptr, try_edit = nullptr;
    HWND tasks[3] = {};
    // The update check on the About page: 0 not asked, 1 asking, then UpdateResult + 2.
    int update = 0;
    std::wstring update_tag;
};

App g;

// Cream cards drawn behind the controls (see WM_ERASEBKGND).
std::vector<RECT> g_cards;
constexpr COLORREF kCardLight = RGB(0xFB, 0xF3, 0xE4);
constexpr COLORREF kCardDark = RGB(0x2A, 0x2A, 0x33);
HBRUSH g_card_brush = nullptr;

COLORREF card_color() { return g.state.dark ? kCardDark : kCardLight; }

void card(int x, int y, int w, int h) { g_cards.push_back(RECT{x, y, x + w, y + h}); }

void refresh_card_brush() {
    if (g_card_brush) DeleteObject(g_card_brush);
    g_card_brush = CreateSolidBrush(card_color());
}

// --- files ---------------------------------------------------------------

std::wstring data_dir() {
    wchar_t buf[MAX_PATH] = {};
    if (FAILED(SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, 0, buf))) return std::wstring();
    std::wstring dir = std::wstring(buf) + L"\\Buuz";
    CreateDirectoryW(dir.c_str(), nullptr);
    return dir;
}

std::string read_file(const std::wstring& path) {
    std::ifstream f(path.c_str(), std::ios::binary);
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

void write_file(const std::wstring& path, const std::string& text) {
    std::ofstream f(path.c_str(), std::ios::binary | std::ios::trunc);
    f << text;
}

void save_state() { write_file(data_dir() + L"\\app.conf", write_app_state(read_file(data_dir() + L"\\app.conf"), g.state)); }
void save_conf() { write_file(data_dir() + L"\\settings.conf", g.conf); }

// --- text ----------------------------------------------------------------

std::wstring widen(const std::string& u8) {
    if (u8.empty()) return std::wstring();
    int n = MultiByteToWideChar(CP_UTF8, 0, u8.data(), static_cast<int>(u8.size()), nullptr, 0);
    std::wstring w(static_cast<size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, u8.data(), static_cast<int>(u8.size()), &w[0], n);
    return w;
}

std::wstring T(const char* id) { return widen(tr(g.state.lang, id)); }

std::wstring replace_all(std::wstring text, const std::wstring& from, const std::wstring& to) {
    for (size_t at = text.find(from); at != std::wstring::npos; at = text.find(from, at + to.size()))
        text.replace(at, from.size(), to);
    return text;
}

// --- Buuz profile --------------------------------------------------------

bool buuz_added() {
    ITfInputProcessorProfiles* profiles = nullptr;
    if (FAILED(CoCreateInstance(CLSID_TF_InputProcessorProfiles, nullptr, CLSCTX_INPROC_SERVER,
                                IID_ITfInputProcessorProfiles, reinterpret_cast<void**>(&profiles))))
        return false;
    BOOL enabled = FALSE;
    HRESULT hr = profiles->IsEnabledLanguageProfile(CLSID_BuuzTextService, kLangMongolian, GUID_BuuzProfile, &enabled);
    profiles->Release();
    return SUCCEEDED(hr) && enabled;
}

std::wstring guid_text(const GUID& g_) {
    wchar_t buf[64] = {};
    StringFromGUID2(g_, buf, 64);
    return buf;
}

// Add Mongolian with Buuz to the user's keyboard list.
void add_buuz() {
    using Fn = BOOL(WINAPI*)(LPCWSTR, DWORD);
    HMODULE input = LoadLibraryW(L"input.dll");
    if (!input) return;
    Fn install = reinterpret_cast<Fn>(reinterpret_cast<void*>(GetProcAddress(input, "InstallLayoutOrTip")));
    if (install) install((L"0450:" + guid_text(CLSID_BuuzTextService) + guid_text(GUID_BuuzProfile)).c_str(), 0);
    FreeLibrary(input);
}

// --- controls ------------------------------------------------------------

HWND add(HWND h) {
    g.controls.push_back(h);
    return h;
}

HWND label(const std::wstring& text, int x, int y, int w, int h, HFONT font = nullptr, DWORD style = 0) {
    HWND c = CreateWindowExW(0, L"STATIC", text.c_str(), WS_CHILD | WS_VISIBLE | style, x, y, w, h, g.hwnd, nullptr,
                             nullptr, nullptr);
    SendMessageW(c, WM_SETFONT, reinterpret_cast<WPARAM>(font ? font : g.font), TRUE);
    return add(c);
}

// Loads the Buuz Buddy picture from the resources and scales it to `size`
// pixels. The window is white, so the picture is blended on white here.
HBITMAP load_buddy(int size) {
    HRSRC res = FindResourceW(nullptr, MAKEINTRESOURCEW(101), RT_RCDATA);
    if (!res) return nullptr;
    HGLOBAL mem = LoadResource(nullptr, res);
    const void* data = mem ? LockResource(mem) : nullptr;
    const DWORD len = SizeofResource(nullptr, res);
    if (!data || len == 0) return nullptr;

    IWICImagingFactory* factory = nullptr;
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory))))
        return nullptr;
    HBITMAP result = nullptr;
    IWICStream* stream = nullptr;
    IWICBitmapDecoder* decoder = nullptr;
    IWICBitmapFrameDecode* frame = nullptr;
    IWICBitmapScaler* scaler = nullptr;
    IWICFormatConverter* conv = nullptr;
    if (SUCCEEDED(factory->CreateStream(&stream)) &&
        SUCCEEDED(stream->InitializeFromMemory(const_cast<BYTE*>(static_cast<const BYTE*>(data)), len)) &&
        SUCCEEDED(factory->CreateDecoderFromStream(stream, nullptr, WICDecodeMetadataCacheOnDemand, &decoder)) &&
        SUCCEEDED(decoder->GetFrame(0, &frame)) && SUCCEEDED(factory->CreateBitmapScaler(&scaler)) &&
        SUCCEEDED(scaler->Initialize(frame, static_cast<UINT>(size), static_cast<UINT>(size),
                                     WICBitmapInterpolationModeFant)) &&
        SUCCEEDED(factory->CreateFormatConverter(&conv)) &&
        SUCCEEDED(conv->Initialize(scaler, GUID_WICPixelFormat32bppBGRA, WICBitmapDitherTypeNone, nullptr, 0.0,
                                   WICBitmapPaletteTypeCustom))) {
        BITMAPINFO bi = {};
        bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth = size;
        bi.bmiHeader.biHeight = -size;
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        void* bits = nullptr;
        result = CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (result && bits &&
            SUCCEEDED(conv->CopyPixels(nullptr, static_cast<UINT>(size) * 4, static_cast<UINT>(size) * 4 * size,
                                       static_cast<BYTE*>(bits)))) {
            BYTE* px = static_cast<BYTE*>(bits);
            for (int i = 0; i < size * size; ++i, px += 4) {
                const int a = px[3];
                for (int c = 0; c < 3; ++c) px[c] = static_cast<BYTE>((px[c] * a + 255 * (255 - a)) / 255);
                px[3] = 255;
            }
        } else if (result) {
            DeleteObject(result);
            result = nullptr;
        }
    }
    if (conv) conv->Release();
    if (scaler) scaler->Release();
    if (frame) frame->Release();
    if (decoder) decoder->Release();
    if (stream) stream->Release();
    factory->Release();
    return result;
}

// A picture of the Buuz Buddy at (x, y), `size` pixels square. Falls back to
// the dumpling emoji if the picture cannot load. Each size loads once.
void buddy(int x, int y, int size) {
    static std::vector<std::pair<int, HBITMAP>> cache;
    HBITMAP bmp = nullptr;
    for (const auto& c : cache)
        if (c.first == size) bmp = c.second;
    if (!bmp) {
        bmp = load_buddy(size);
        if (bmp) cache.emplace_back(size, bmp);
    }
    if (!bmp) {
        label(L"🥟", x, y, size, size, g.font_title);
        return;
    }
    HWND c = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_BITMAP, x, y, size, size, g.hwnd, nullptr,
                             nullptr, nullptr);
    SendMessageW(c, STM_SETIMAGE, IMAGE_BITMAP, reinterpret_cast<LPARAM>(bmp));
    add(c);
}

HWND button(const std::wstring& text, int id, int x, int y, int w, int h, DWORD style = BS_PUSHBUTTON) {
    if (style == BS_PUSHBUTTON) style = BS_OWNERDRAW;  // plain buttons get the rounded look
    HWND c = CreateWindowExW(0, L"BUTTON", text.c_str(), WS_CHILD | WS_VISIBLE | WS_TABSTOP | style, x, y, w, h, g.hwnd,
                             reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), nullptr, nullptr);
    SendMessageW(c, WM_SETFONT, reinterpret_cast<WPARAM>(g.font), TRUE);
    return add(c);
}

HWND primary(const std::wstring& text, int x, int y) { return button(text, kIdPrimary, x, y, 170, 40, BS_OWNERDRAW); }

void clear_controls() {
    KillTimer(g.hwnd, kTimerAdded);
    for (HWND c : g.controls) DestroyWindow(c);
    g.controls.clear();
    g_cards.clear();
    g.add_status = g.shortcut_status = g.try_edit = nullptr;
    for (HWND& t : g.tasks) t = nullptr;
}

void build();

void go_step(int step) {
    g.state.step = step;
    save_state();
    build();
}

void finish_onboarding() {
    g.state.onboarded = true;
    g.state.step = 0;
    save_state();
    g.onboarding = false;
    g.page = kHome;
    build();
}

// --- pages ---------------------------------------------------------------

void common_nav(bool can_back, const std::wstring& next_text, bool next_enabled = true) {
    if (can_back) button(T("btn_back"), kIdBack, 40, 460, 100, 36);
    HWND p = primary(next_text, kWidth - 40 - 170 - 16, 454);
    EnableWindow(p, next_enabled);
}

void update_add_status() {
    if (!g.add_status) return;
    bool ok = buuz_added();
    SetWindowTextW(g.add_status, (ok ? L"✅  " + T("add_status_done") : L"⏳  " + T("add_status_waiting")).c_str());
    HWND next = GetDlgItem(g.hwnd, kIdPrimary);
    if (next) EnableWindow(next, ok);
}

void update_try_tasks() {
    if (!g.try_edit) return;
    wchar_t buf[512] = {};
    GetWindowTextW(g.try_edit, buf, 512);
    const std::wstring text = buf;
    const char* ids[3] = {"try_task1", "try_task2", "try_task3"};
    const wchar_t* expect[3] = {L"сайн байна уу", L"баярлалаа", L"өнөөдөр"};
    for (int i = 0; i < 3; ++i) {
        bool done = text.find(expect[i]) != std::wstring::npos;
        SetWindowTextW(g.tasks[i], ((done ? L"✅  " : L"○  ") + T(ids[i])).c_str());
    }
}

void page_welcome() {
    buddy(40, 30, 100);
    label(T("welcome_title"), 40, 140, 680, 50, g.font_big);
    label(T("welcome_line"), 40, 200, 680, 30);
    label(widen(tr(g.state.lang, "welcome_demo_in")) + L"   →   " + widen(tr(g.state.lang, "welcome_demo_out")), 40, 250,
          680, 40, g.font_big);
    label(T("welcome_credit"), 40, 400, 680, 40);
    primary(T("btn_start"), kWidth - 40 - 170 - 16, 454);
}

void page_privacy() {
    buddy(40, 14, 48);
    card(40, 140, 680, 250);
    label(T("privacy_title"), 40, 70, 680, 50, g.font_big);
    const char* ids[4] = {"privacy_offline", "privacy_nokeys", "privacy_noaccount", "privacy_password"};
    const wchar_t* icons[4] = {L"📴", L"🙈", L"👤", L"🔐"};
    for (int i = 0; i < 4; ++i) label(std::wstring(icons[i]) + L"   " + T(ids[i]), 60, 150 + i * 60, 640, 40, g.font_big);
    common_nav(true, T("btn_gotit"));
}

void page_add() {
    buddy(40, 14, 48);
    label(T("add_title"), 40, 70, 680, 50, g.font_big);
    label(T("add_line"), 40, 130, 680, 30);
    g.add_status = label(L"", 40, 190, 400, 40, g.font_big);
    button(T("btn_add"), kIdSecondary, 40, 250, 170, 40);
    label(T("add_manual"), 40, 330, 680, 60);
    button(T("btn_open_settings"), kIdSecondary + 1, 40, 400, 240, 36);
    common_nav(true, T("btn_next"), false);
    update_add_status();
    SetTimer(g.hwnd, kTimerAdded, 1000, nullptr);
}

void page_shortcut() {
    buddy(40, 14, 48);
    card(40, 140, 680, 160);
    label(T("shortcut_title"), 40, 70, 680, 50, g.font_big);
    label(L"⭐  ⊞  " + T("shortcut_win_space"), 60, 150, 640, 36, g.font_big);
    label(L"⌨️  " + T("shortcut_alt_shift"), 60, 200, 640, 36, g.font_big);
    HWND soon = label(L"⌃  " + T("shortcut_ctrl_space") + L"  (" + T("typing_soon") + L")", 60, 250, 640, 36, g.font_big);
    EnableWindow(soon, FALSE);
    label(T("shortcut_try") + L" 👉", 40, 330, 680, 30);
    g.shortcut_status = label(L"", 40, 370, 680, 40, g.font_big);
    common_nav(true, T("btn_next"));
}

void page_try() {
    buddy(40, 14, 48);
    label(T("try_title"), 40, 70, 680, 50, g.font_big);
    label(T("try_hint"), 40, 125, 680, 30);
    const char* ids[3] = {"try_task1", "try_task2", "try_task3"};
    for (int i = 0; i < 3; ++i) g.tasks[i] = label(L"", 40, 170 + i * 34, 680, 30);
    g.try_edit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, 40,
                                 290, 680, 40, g.hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdTryEdit)), nullptr,
                                 nullptr);
    SendMessageW(g.try_edit, WM_SETFONT, reinterpret_cast<WPARAM>(g.font_big), TRUE);
    SendMessageW(g.try_edit, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(T("try_placeholder").c_str()));
    add(g.try_edit);
    (void)ids;
    update_try_tasks();
    common_nav(true, T("btn_next"));
    button(T("btn_skip"), kIdSecondary, kWidth - 40 - 170 - 16 - 94, 458, 80, 32);
}

void page_tip() {
    buddy(40, 14, 48);
    card(40, 142, 680, 92);
    card(40, 252, 680, 92);
    label(T("tip_title"), 40, 70, 680, 50, g.font_big);
    label(L"🪄  " + T("tip_harmony_title"), 40, 150, 680, 36, g.font_big);
    label(T("tip_harmony_line"), 80, 190, 640, 30);
    label(L"🎯  " + T("tip_keys_title"), 40, 260, 680, 36, g.font_big);
    label(T("tip_keys_line"), 80, 300, 640, 30);
    common_nav(true, T("btn_next"));
}

void page_done() {
    buddy(40, 30, 100);
    label(T("done_title"), 40, 150, 680, 50, g.font_big);
    label(T("done_where"), 40, 220, 680, 30);
    label(T("done_recap"), 40, 260, 680, 30);
    label(T("home_cheat"), 40, 300, 680, 30);
    primary(T("btn_finish"), kWidth - 40 - 170 - 16, 454);
}

void page_settings() {
    // Sidebar.
    const char* nav[kPageCount] = {"nav_home", "nav_typing", "nav_shortcuts", "nav_privacy", "nav_general", "nav_about"};
    const wchar_t* icons[kPageCount] = {L"🏠", L"✍️", L"⌨️", L"🔒", L"⚙️", L"ℹ️"};
    for (int i = 0; i < kPageCount; ++i) {
        HWND b = button(std::wstring(icons[i]) + L"  " + T(nav[i]), kIdNavBase + i, 16, 70 + i * 48, 180, 40,
                        BS_PUSHBUTTON | BS_LEFT);
        if (i == g.page) EnableWindow(b, FALSE);
    }
    const int x = 230, w = 490;
    switch (g.page) {
        case kHome: {
            bool ok = buuz_added();
            card(x - 12, 62, w + 24, 52);
            card(x - 12, 120, w + 24, 86);
            card(x - 12, 212, w + 24, 76);
            card(x - 12, 294, w + 24, 112);
            label((ok ? L"✅  " + T("home_ok") : L"⚠️  " + T("home_fix")), x, 70, ok ? w : 300, 36, g.font_big);
            if (!ok) button(T("btn_add"), kIdSecondary, x + 310, 68, 170, 36);
            // Try-it box. Leave g.try_edit empty: the checklist belongs to onboarding only.
            label(T("try_title"), x, 124, w, 28, g.font_big);
            g.try_edit = nullptr;
            HWND edit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                                        x, 158, w, 36, g.hwnd, nullptr, nullptr, nullptr);
            SendMessageW(edit, WM_SETFONT, reinterpret_cast<WPARAM>(g.font_big), TRUE);
            SendMessageW(edit, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(T("try_placeholder").c_str()));
            add(edit);
            // Keys table.
            label(T("tip_keys_title"), x, 216, w, 28, g.font_big);
            const wchar_t* keys[4] = {L"q", L"w", L"'", L"\""};
            const wchar_t* outs[4] = {L"ө", L"ү", L"ь", L"ъ"};
            for (int i = 0; i < 4; ++i) {
                label(keys[i], x + 20 + i * 110, 250, 40, 30, g.font_big);
                label(L"→ " + std::wstring(outs[i]), x + 56 + i * 110, 250, 60, 30, g.font_big);
            }
            // Shortcut.
            label(T("shortcut_title"), x, 300, w, 28, g.font_big);
            label(L"⊞  " + T("shortcut_win_space"), x + 20, 334, w - 20, 30);
            label(L"⌨️  " + T("shortcut_alt_shift"), x + 20, 366, w - 20, 30);
            break;
        }
        case kTyping: {
            size_t n = 0;
            const TypingOption* opts = typing_options(&n);
            for (size_t i = 0; i < n; ++i) {
                std::wstring text = T(opts[i].label_id);
                if (opts[i].soon) text += L"  (" + T("typing_soon") + L")";
                HWND c = button(text, kIdOptionBase + static_cast<int>(i), x, 80 + static_cast<int>(i) * 44, w, 36,
                                BS_AUTOCHECKBOX);
                SendMessageW(c, BM_SETCHECK, option_on(g.conf, opts[i]) ? BST_CHECKED : BST_UNCHECKED, 0);
                if (opts[i].soon) EnableWindow(c, FALSE);
            }
            break;
        }
        case kShortcuts:
            label(L"⭐  ⊞  " + T("shortcut_win_space"), x, 80, w, 36, g.font_big);
            label(L"⌨️  " + T("shortcut_alt_shift"), x, 130, w, 36, g.font_big);
            break;
        case kPrivacyPage: {
            card(x - 12, 72, w + 24, 212);
            const char* ids[4] = {"privacy_offline", "privacy_nokeys", "privacy_noaccount", "privacy_password"};
            const wchar_t* ic[4] = {L"📴", L"🙈", L"👤", L"🔐"};
            for (int i = 0; i < 4; ++i) label(std::wstring(ic[i]) + L"   " + T(ids[i]), x, 80 + i * 50, w, 36, g.font_big);
            break;
        }
        case kGeneral:
            label(T("general_language"), x, 80, w, 30);
            button(g.state.lang == Lang::Mongolian ? L"Монгол → English" : L"English → Монгол", kIdLang, x, 112, 200, 36);
            label(T("general_theme"), x, 180, w, 30);
            button(g.state.dark ? T("general_theme_dark") : T("general_theme_light"), kIdTheme, x, 212, 200, 36);
            button(T("general_rerun"), kIdRerun, x, 290, 260, 36);
            break;
        case kAbout:
            label(L"🥟  Buuz 2.0", x, 80, w, 40, g.font_big);
            label(T("about_credit"), x, 140, w, 50);
            label(T("about_license"), x, 200, w, 30);
            button(L"💬  " + T("about_feedback"), kIdFeedback, x, 250, 240, 36);
            button(L"🔄  " + T("update_check"), kIdUpdate, x, 300, 240, 36);
            label(T("update_hint"), x + 256, 306, w - 256, 30);
            if (g.update > 0) {
                std::wstring line;
                if (g.update == 1) line = L"⏳";
                else if (g.update == kUpdateFailed + 2) line = T("update_error");
                else if (g.update == kUpdateCurrent + 2) line = T("update_current");
                else line = replace_all(T("update_available"), L"{version}", g.update_tag);
                label(line, x, 346, w, 30);
                if (g.update == kUpdateNewer + 2) button(T("update_download"), kIdUpdateOpen, x, 380, 160, 36);
            }
            break;
    }
}

void build() {
    clear_controls();
    // Language switch: shows the other language, as on the website.
    button(widen(tr(g.state.lang, "lang_toggle")), kIdLang, kWidth - 40 - 60, 12, 60, 30);
    if (!g.onboarding) {
        page_settings();
    } else {
        switch (g.state.step) {
            case kWelcome: page_welcome(); break;
            case kPrivacy: page_privacy(); break;
            case kAdd: page_add(); break;
            case kShortcut: page_shortcut(); break;
            case kTry: page_try(); break;
            case kTip: page_tip(); break;
            default: page_done(); break;
        }
    }
    InvalidateRect(g.hwnd, nullptr, TRUE);
}

void toggle_lang() {
    g.state.lang = other(g.state.lang);
    save_state();
    build();
}

void on_command(int id, int code) {
    if (id == kIdLang) return toggle_lang();
    if (id == kIdTryEdit) {
        if (code == EN_CHANGE) update_try_tasks();
        return;
    }
    if (g.onboarding) {
        if (id == kIdPrimary) return g.state.step >= kDone ? finish_onboarding() : go_step(g.state.step + 1);
        if (id == kIdBack && g.state.step > 0) return go_step(g.state.step - 1);
        if (id == kIdSecondary) {
            if (g.state.step == kAdd) return add_buuz();
            if (g.state.step == kTry) return go_step(g.state.step + 1);
        }
        if (id == kIdSecondary + 1) ShellExecuteW(nullptr, L"open", L"ms-settings:regionlanguage", nullptr, nullptr, SW_SHOW);
        return;
    }
    if (id >= kIdNavBase && id < kIdNavBase + kPageCount) {
        g.page = id - kIdNavBase;
        return build();
    }
    if (id >= kIdOptionBase && id < kIdOptionBase + 20) {
        size_t n = 0;
        const TypingOption* opts = typing_options(&n);
        size_t i = static_cast<size_t>(id - kIdOptionBase);
        if (i < n && !opts[i].soon) {
            bool on = SendMessageW(GetDlgItem(g.hwnd, id), BM_GETCHECK, 0, 0) == BST_CHECKED;
            g.conf = set_option(g.conf, opts[i], on);
            save_conf();
        }
        return;
    }
    if (id == kIdSecondary) {
        add_buuz();
        return build();
    }
    if (id == kIdTheme) {
        g.state.dark = !g.state.dark;
        save_state();
        DeleteObject(g.bg);
        g.bg = CreateSolidBrush(g.state.dark ? RGB(0x1E, 0x1E, 0x24) : RGB(0xFF, 0xFF, 0xFF));
        refresh_card_brush();
        return build();
    }
    if (id == kIdRerun) {
        g.onboarding = true;
        g.state.step = 0;
        return build();
    }
    if (id == kIdUpdate && g.update != 1) {
        g.update = 1;
        update_check_async(g.hwnd, kMsgUpdate, kVersion);
        return build();
    }
    if (id == kIdUpdateOpen)
        ShellExecuteW(nullptr, L"open", L"https://github.com/thetengis/buuz/releases/latest", nullptr, nullptr, SW_SHOW);
    if (id == kIdFeedback) ShellExecuteW(nullptr, L"open", L"https://github.com/thetengis/buuz/issues", nullptr, nullptr, SW_SHOW);
}

void draw_primary(const DRAWITEMSTRUCT* d) {
    HBRUSH b = CreateSolidBrush(kBlue);
    HBRUSH edge = CreateSolidBrush(RGB(0x1F, 0x4F, 0xA8));  // the pressed 4 px bottom edge
    RECT r = d->rcItem;
    const bool disabled = (d->itemState & ODS_DISABLED) != 0;
    if (disabled) {
        DeleteObject(b);
        b = CreateSolidBrush(RGB(0xB8, 0xC4, 0xDC));
    }
    FillRect(d->hDC, &r, g.bg);  // square corners show the window colour
    HGDIOBJ old_pen = SelectObject(d->hDC, GetStockObject(NULL_PEN));
    HGDIOBJ old_brush = SelectObject(d->hDC, disabled ? b : edge);
    RoundRect(d->hDC, r.left, r.top, r.right + 1, r.bottom + 1, 28, 28);  // the 4 px bottom edge
    SelectObject(d->hDC, b);
    RoundRect(d->hDC, r.left, r.top, r.right + 1, r.bottom - 3, 28, 28);
    SelectObject(d->hDC, old_pen);
    SelectObject(d->hDC, old_brush);
    wchar_t text[128] = {};
    GetWindowTextW(d->hwndItem, text, 128);
    SetBkMode(d->hDC, TRANSPARENT);
    SetTextColor(d->hDC, RGB(255, 255, 255));
    HGDIOBJ old = SelectObject(d->hDC, g.font);
    r.bottom -= 2;
    DrawTextW(d->hDC, text, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(d->hDC, old);
    if (d->itemState & ODS_FOCUS) {
        RECT f = d->rcItem;
        InflateRect(&f, -3, -3);
        DrawFocusRect(d->hDC, &f);
    }
    DeleteObject(b);
    DeleteObject(edge);
}

// Rounded outline button for every owner-drawn button except the primary one.
void draw_secondary(const DRAWITEMSTRUCT* d) {
    RECT r = d->rcItem;
    const bool disabled = (d->itemState & ODS_DISABLED) != 0;
    const bool pressed = (d->itemState & ODS_SELECTED) != 0;
    // Corners show the card or window colour behind the button.
    RECT at;
    GetWindowRect(d->hwndItem, &at);
    MapWindowPoints(nullptr, g.hwnd, reinterpret_cast<POINT*>(&at), 2);
    const POINT mid{(at.left + at.right) / 2, (at.top + at.bottom) / 2};
    bool in_card = false;
    for (const RECT& c : g_cards) in_card = in_card || PtInRect(&c, mid);
    HBRUSH back = in_card ? g_card_brush : g.bg;
    FillRect(d->hDC, &r, back);
    const COLORREF fill = g.state.dark ? (pressed ? RGB(0x44, 0x44, 0x50) : RGB(0x34, 0x34, 0x3E))
                                       : (pressed ? RGB(0xF3, 0xEA, 0xD8) : RGB(0xFF, 0xFF, 0xFF));
    HBRUSH fill_brush = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, 1, g.state.dark ? RGB(0x5A, 0x5A, 0x66) : RGB(0xD9, 0xD0, 0xBE));
    HGDIOBJ old_pen = SelectObject(d->hDC, pen);
    HGDIOBJ old_brush = SelectObject(d->hDC, fill_brush);
    RoundRect(d->hDC, r.left, r.top, r.right, r.bottom, 20, 20);
    SelectObject(d->hDC, old_pen);
    SelectObject(d->hDC, old_brush);
    DeleteObject(pen);
    DeleteObject(fill_brush);
    wchar_t text[128] = {};
    GetWindowTextW(d->hwndItem, text, 128);
    SetBkMode(d->hDC, TRANSPARENT);
    SetTextColor(d->hDC, disabled ? RGB(0x9A, 0x9A, 0xA4) : (g.state.dark ? RGB(0xEE, 0xEE, 0xF2) : RGB(0x22, 0x22, 0x2A)));
    HGDIOBJ old_font = SelectObject(d->hDC, g.font);
    DrawTextW(d->hDC, text, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(d->hDC, old_font);
    if (d->itemState & ODS_FOCUS) {
        RECT f = d->rcItem;
        InflateRect(&f, -4, -4);
        DrawFocusRect(d->hDC, &f);
    }
}

LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_COMMAND: on_command(LOWORD(wp), HIWORD(wp)); return 0;
        case WM_TIMER:
            if (wp == kTimerAdded) update_add_status();
            return 0;
        case kMsgUpdate: {
            std::unique_ptr<std::wstring> tag(reinterpret_cast<std::wstring*>(lp));
            g.update = static_cast<int>(wp) + 2;
            g.update_tag = tag ? *tag : std::wstring();
            if (!g.onboarding && g.page == kAbout) build();
            return 0;
        }
        case WM_INPUTLANGCHANGE:
            if (g.shortcut_status) SetWindowTextW(g.shortcut_status, (L"✅  " + T("shortcut_ok")).c_str());
            return 0;
        case WM_DRAWITEM:
            if (wp == kIdPrimary) {
                draw_primary(reinterpret_cast<const DRAWITEMSTRUCT*>(lp));
                return TRUE;
            }
            if (reinterpret_cast<const DRAWITEMSTRUCT*>(lp)->CtlType == ODT_BUTTON) {
                draw_secondary(reinterpret_cast<const DRAWITEMSTRUCT*>(lp));
                return TRUE;
            }
            break;
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLORBTN: {
            HDC dc = reinterpret_cast<HDC>(wp);
            SetTextColor(dc, g.state.dark ? RGB(0xEE, 0xEE, 0xF2) : RGB(0x22, 0x22, 0x2A));
            RECT cr;
            GetWindowRect(reinterpret_cast<HWND>(lp), &cr);
            MapWindowPoints(nullptr, hwnd, reinterpret_cast<POINT*>(&cr), 2);
            const POINT mid{(cr.left + cr.right) / 2, (cr.top + cr.bottom) / 2};
            for (const RECT& c : g_cards) {
                if (PtInRect(&c, mid)) {
                    SetBkColor(dc, card_color());
                    return reinterpret_cast<LRESULT>(g_card_brush);
                }
            }
            SetBkColor(dc, g.state.dark ? RGB(0x1E, 0x1E, 0x24) : RGB(0xFF, 0xFF, 0xFF));
            return reinterpret_cast<LRESULT>(g.bg);
        }
        case WM_ERASEBKGND: {
            RECT r;
            GetClientRect(hwnd, &r);
            HDC dc = reinterpret_cast<HDC>(wp);
            FillRect(dc, &r, g.bg);
            if (!g_cards.empty()) {
                HGDIOBJ old_pen = SelectObject(dc, GetStockObject(NULL_PEN));
                HGDIOBJ old_brush = SelectObject(dc, g_card_brush);
                for (const RECT& c : g_cards) RoundRect(dc, c.left, c.top, c.right + 1, c.bottom + 1, 16, 16);
                SelectObject(dc, old_pen);
                SelectObject(dc, old_brush);
            }
            if (g.onboarding && g.state.step >= kPrivacy && g.state.step <= kTip) {
                // Progress dots: one per step from Privacy to Tip, the current one as a pill.
                const int count = kTip - kPrivacy + 1, gap = 8, dot = 8, wide = 24, y = 470;
                const int total = (count - 1) * (dot + gap) + wide;
                int x = (kWidth - 16 - total) / 2;
                HGDIOBJ pen = SelectObject(dc, GetStockObject(NULL_PEN));
                HBRUSH on = CreateSolidBrush(RGB(0xFF, 0x7A, 0x2F));
                HBRUSH off = CreateSolidBrush(g.state.dark ? RGB(0x4A, 0x4A, 0x55) : RGB(0xE6, 0xDB, 0xC8));
                for (int i = 0; i < count; ++i) {
                    const bool now = i == g.state.step - kPrivacy;
                    const int w = now ? wide : dot;
                    SelectObject(dc, now ? on : off);
                    RoundRect(dc, x, y, x + w + 1, y + dot + 1, dot, dot);
                    x += w + gap;
                }
                SelectObject(dc, pen);
                DeleteObject(on);
                DeleteObject(off);
            }
            return 1;
        }
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        default: break;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

HFONT make_font(int pt, int weight) {
    HDC dc = GetDC(nullptr);
    int h = -MulDiv(pt, GetDeviceCaps(dc, LOGPIXELSY), 72);
    ReleaseDC(nullptr, dc);
    return CreateFontW(h, 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                       CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
}

}  // namespace

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int show) {
    // One window only: a second start brings the first to the front.
    HANDLE once = CreateMutexW(nullptr, TRUE, L"Local\\BuuzSettingsApp");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND other_window = FindWindowW(L"BuuzSettingsWindow", nullptr);
        if (other_window) SetForegroundWindow(other_window);
        return 0;
    }
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    g.state = parse_app_state(read_file(data_dir() + L"\\app.conf"));
    g.conf = read_file(data_dir() + L"\\settings.conf");
    g.onboarding = !g.state.onboarded;
    g.bg = CreateSolidBrush(g.state.dark ? RGB(0x1E, 0x1E, 0x24) : RGB(0xFF, 0xFF, 0xFF));
    refresh_card_brush();
    g.font = make_font(11, FW_NORMAL);
    g.font_big = make_font(16, FW_SEMIBOLD);
    g.font_title = make_font(40, FW_NORMAL);

    WNDCLASSW wc = {};
    wc.lpfnWndProc = wnd_proc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = L"BuuzSettingsWindow";
    RegisterClassW(&wc);

    RECT r = {0, 0, kWidth, kHeight};
    const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;  // fixed size
    AdjustWindowRect(&r, style, FALSE);
    int w = r.right - r.left, h = r.bottom - r.top;
    int x = (GetSystemMetrics(SM_CXSCREEN) - w) / 2, y = (GetSystemMetrics(SM_CYSCREEN) - h) / 2;
    g.hwnd = CreateWindowExW(0, wc.lpszClassName, L"Buuz 2.0", style, x, y, w, h, nullptr, nullptr, inst, nullptr);
    build();
    ShowWindow(g.hwnd, show);

    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0) > 0) {
        if (!IsDialogMessageW(g.hwnd, &m)) {
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
    }
    CoUninitialize();
    CloseHandle(once);
    return 0;
}
