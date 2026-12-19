#include <windows.h>
#include <commctrl.h>
#include <richedit.h>
#include <shellapi.h>

#include <string>

#include "engine.hpp"
#include "physical_keys.hpp"

namespace {
constexpr int modeId = 101, digitsId = 102, copyId = 103, layoutId = 104;
HWND editor, modeButton, digitsButton, copyButton, layoutButton;
HFONT bodyFont, buttonFont;
taktak::Engine engine;
bool marathi = true, western = false;
LONG pendingStart = 0, pendingEnd = 0;

std::wstring utf16(const std::u32string& text) {
    std::wstring result;
    for (auto scalar : text) {
        if (scalar <= 0xffff) {
            result.push_back(static_cast<wchar_t>(scalar));
        } else {
            scalar -= 0x10000;
            result.push_back(static_cast<wchar_t>(0xd800 + (scalar >> 10)));
            result.push_back(static_cast<wchar_t>(0xdc00 + (scalar & 0x3ff)));
        }
    }
    return result;
}

bool composing() { return pendingStart != pendingEnd; }

void apply(const taktak::Update& update) {
    if (composing()) {
        CHARRANGE pending{pendingStart, pendingEnd};
        SendMessage(editor, EM_EXSETSEL, 0, reinterpret_cast<LPARAM>(&pending));
    }
    auto text = utf16(update.committed);
    const auto preview = utf16(update.preedit);
    text += preview;
    SendMessage(editor, EM_REPLACESEL, TRUE, reinterpret_cast<LPARAM>(text.c_str()));
    CHARRANGE selection{};
    SendMessage(editor, EM_EXGETSEL, 0, reinterpret_cast<LPARAM>(&selection));
    pendingEnd = selection.cpMax;
    pendingStart = pendingEnd - static_cast<LONG>(preview.size());
}

void finish() {
    if (!composing() && engine.preedit().empty()) {
        engine.commit();
        return;
    }
    const auto update = engine.commit();
    apply(update);
}

bool down(int key) { return (GetKeyState(key) & 0x8000) != 0; }

LRESULT CALLBACK editorProc(HWND window, UINT message, WPARAM w, LPARAM l,
                            UINT_PTR, DWORD_PTR) {
    using taktak::keys::Kind;
    if (message == WM_KEYDOWN && marathi) {
        const auto key = taktak::keys::classify(static_cast<unsigned>(w),
            static_cast<std::uint32_t>(l), down(VK_SHIFT),
            down(VK_CONTROL) || down(VK_MENU), (GetKeyState(VK_CAPITAL) & 1) != 0);
        switch (key.kind) {
        case Kind::Modifier: break;
        case Kind::Text: apply(engine.feed(key.value)); return 0;
        case Kind::Numpad: apply(engine.feed_numpad(key.value)); return 0;
        case Kind::Backspace:
            break;
        case Kind::Escape:
            if (composing() || !engine.preedit().empty()) {
                apply(engine.cancel());
                return 0;
            }
            finish();
            break;
        case Kind::Pass: finish(); break;
        }
    }
    if (message == WM_CHAR && w == VK_BACK && marathi && !down(VK_CONTROL)) {
        if (auto update = engine.backspace(); update.handled) {
            apply(update);
            return 0;
        }
        finish();
    }
    if (message == WM_KILLFOCUS || message == WM_LBUTTONDOWN ||
        message == WM_RBUTTONDOWN || message == WM_PASTE ||
        message == WM_CUT || message == WM_CLEAR || message == WM_UNDO ||
        message == WM_IME_STARTCOMPOSITION) {
        finish();
    }
    return DefSubclassProc(window, message, w, l);
}

HWND button(HWND parent, const wchar_t* label, int id) {
    HWND control = CreateWindowW(L"BUTTON", label, WS_CHILD | WS_VISIBLE | WS_TABSTOP,
        0, 0, 0, 0, parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        GetModuleHandleW(nullptr), nullptr);
    SendMessage(control, WM_SETFONT, reinterpret_cast<WPARAM>(buttonFont), FALSE);
    return control;
}

LRESULT CALLBACK windowProc(HWND window, UINT message, WPARAM w, LPARAM l) {
    switch (message) {
    case WM_CREATE: {
        buttonFont = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
        bodyFont = CreateFontW(-23, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
            DEFAULT_PITCH, L"Nirmala UI");
        modeButton = button(window, L"Typing: Marathi", modeId);
        digitsButton = button(window, L"Digits: १२३", digitsId);
        copyButton = button(window, L"Copy all", copyId);
        layoutButton = button(window, L"Keyboard guide", layoutId);
        editor = CreateWindowExW(WS_EX_CLIENTEDGE, MSFTEDIT_CLASS, L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | ES_MULTILINE |
            ES_AUTOVSCROLL | ES_WANTRETURN, 0, 0, 0, 0, window, nullptr,
            GetModuleHandleW(nullptr), nullptr);
        if (!editor || !SetWindowSubclass(editor, editorProc, 1, 0)) return -1;
        SendMessage(editor, WM_SETFONT, reinterpret_cast<WPARAM>(bodyFont), TRUE);
        SendMessage(editor, EM_EXLIMITTEXT, 0, 2000000);
        SetFocus(editor);
        return 0;
    }
    case WM_GETMINMAXINFO:
        reinterpret_cast<MINMAXINFO*>(l)->ptMinTrackSize = {522, 280};
        return 0;
    case WM_SIZE:
        MoveWindow(modeButton, 12, 12, 116, 30, TRUE);
        MoveWindow(digitsButton, 136, 12, 102, 30, TRUE);
        MoveWindow(copyButton, 246, 12, 86, 30, TRUE);
        MoveWindow(layoutButton, 340, 12, 125, 30, TRUE);
        if (LOWORD(l) >= 24 && HIWORD(l) >= 66)
            MoveWindow(editor, 12, 54, LOWORD(l) - 24, HIWORD(l) - 66, TRUE);
        return 0;
    case WM_COMMAND:
        switch (LOWORD(w)) {
        case modeId:
            finish();
            marathi = !marathi;
            SetWindowTextW(modeButton, marathi ? L"Typing: Marathi" : L"Typing: Windows");
            break;
        case digitsId:
            finish();
            western = !western;
            engine.set_digits(western ? taktak::Digits::Western : taktak::Digits::Marathi);
            SetWindowTextW(digitsButton, western ? L"Digits: 123" : L"Digits: १२३");
            break;
        case copyId: {
            finish();
            CHARRANGE selection{};
            SendMessage(editor, EM_EXGETSEL, 0, reinterpret_cast<LPARAM>(&selection));
            SendMessage(editor, EM_SETSEL, 0, -1);
            SendMessage(editor, WM_COPY, 0, 0);
            SendMessage(editor, EM_EXSETSEL, 0, reinterpret_cast<LPARAM>(&selection));
            break;
        }
        case layoutId: {
            wchar_t executable[MAX_PATH]{};
            const DWORD count = GetModuleFileNameW(nullptr, executable, MAX_PATH);
            if (count && count < MAX_PATH) {
                std::wstring path(executable, count);
                path.resize(path.find_last_of(L'\\') + 1);
                path += L"Keyboard-Layout.html";
                if (reinterpret_cast<INT_PTR>(ShellExecuteW(window, L"open", path.c_str(),
                        nullptr, nullptr, SW_SHOWNORMAL)) > 32) break;
            }
            MessageBoxW(window, L"Keyboard guide could not be opened.", L"Vishwa Marathi Editor", MB_OK);
            break;
        }
        default: return 0;
        }
        SetFocus(editor);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(window, message, w, l);
}
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show) {
    HMODULE richEdit = LoadLibraryW(L"Msftedit.dll");
    if (!richEdit) return 1;
    WNDCLASSW windowClass{};
    windowClass.hInstance = instance;
    windowClass.lpszClassName = L"VishwaMarathiEditor";
    windowClass.lpfnWndProc = windowProc;
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    windowClass.hbrBackground = GetSysColorBrush(COLOR_BTNFACE);
    if (!RegisterClassW(&windowClass)) return 1;
    HWND window = CreateWindowW(windowClass.lpszClassName, L"Vishwa Marathi Editor",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 760, 520,
        nullptr, nullptr, instance, nullptr);
    if (!window) return 1;
    ShowWindow(window, show);
    SetFocus(editor);
    MSG message{};
    BOOL result;
    while ((result = GetMessageW(&message, nullptr, 0, 0)) > 0) {
        // Handle visible key presses ourselves to avoid queuing a second WM_CHAR.
        if (message.hwnd == editor && message.message == WM_KEYDOWN && marathi) {
            using taktak::keys::Kind;
            const auto key = taktak::keys::classify(static_cast<unsigned>(message.wParam),
                static_cast<std::uint32_t>(message.lParam), down(VK_SHIFT),
                down(VK_CONTROL) || down(VK_MENU), (GetKeyState(VK_CAPITAL) & 1) != 0);
            if (key.kind == Kind::Text || key.kind == Kind::Numpad || key.kind == Kind::Escape) {
                DispatchMessageW(&message);
                continue;
            }
        }
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    if (bodyFont) DeleteObject(bodyFont);
    FreeLibrary(richEdit);
    return result < 0 ? 1 : static_cast<int>(message.wParam);
}
