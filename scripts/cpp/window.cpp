// The setup window: choose the two discs, watch the build, play.
#include "app.h"
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>
#include <algorithm>
#include <thread>

static const wchar_t *title = L"Star Ocean 3 Recomp";
enum { DISC1 = 100, DISC2, CHOOSE1, CHOOSE2, GO, BAR, STATUS, DETAILS, TEXTURES, LOGS, INTRO, LABEL1, LABEL2 };
enum { LINE = WM_APP, FINISHED, ENDED };   // from the working thread; LINE and FINISHED carry a wstring (FINISHED: null when all went well)

static Options options;
static HWND top;
static HFONT font;
static int dpi = 96;
static bool working = false, ready = false;

void tell(HWND owner, const wstring &text) { MessageBoxW(owner, text.c_str(), title, MB_OK | MB_ICONINFORMATION); }
static int px(int n) { return MulDiv(n, dpi, 96); }
static HWND item(int id) { return GetDlgItem(top, id); }
static wstring text(int id) { wstring s(GetWindowTextLengthW(item(id)) + 1, 0); s.resize(GetWindowTextW(item(id), s.data(), (int)s.size())); return s; }
static void set(int id, const wstring &s) { SetWindowTextW(item(id), s.c_str()); }
static int number(const wstring &file) { try { return discNumber(file); } catch (const Stop &) { return 0; } }

static bool ended(int code) {   // tells of an error the game ended with
    if (code) tell(top, L"The game ended with an error (code " + std::to_wstring(code) + L"). What it wrote is in\n" + (fs::path(options.data) / L"logs\\game.log").wstring());
    return code != 0;
}

static void refresh(const wchar_t *status = nullptr) {
    bool both = !text(DISC1).empty() && !text(DISC2).empty();
    set(GO, ready ? L"Play" : L"Set up");
    EnableWindow(item(GO), !working && (ready || both));
    EnableWindow(item(CHOOSE1), !working);
    EnableWindow(item(CHOOSE2), !working);
    set(STATUS, status ? status : both ? L"Ready to set up." : L"Choose both discs.");
}

static void choose(int n) {
    wchar_t file[32768] = L"";
    wstring caption = L"Disc " + std::to_wstring(n + 1) + L" of Star Ocean: Till the End of Time (USA)";
    OPENFILENAMEW d = {sizeof d};
    d.hwndOwner = top; d.lpstrFilter = L"Disc images (*.iso)\0*.iso\0"; d.lpstrFile = file; d.nMaxFile = 32768; d.lpstrTitle = caption.c_str();
    d.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY | OFN_NOCHANGEDIR | OFN_EXPLORER;
    if (!GetOpenFileNameW(&d)) return;
    int is = number(file);
    if (!is) { tell(top, wstring(file) + L"\n\nThis is not a disc of the USA version (SLUS-20488 and SLUS-20891) as a plain .iso file."); return; }
    ready = false;
    set(DISC1 + is - 1, file);   // the other disc of the two was meant: it goes where it belongs
    int other = 2 - is;
    if (text(DISC1 + other).empty())   // it is often in the same folder
        try {
            for (auto &e : fs::directory_iterator(fs::path(file).parent_path()))
                if (same(e.path().extension().wstring(), L".iso") && number(e.path().wstring()) == other + 1) { set(DISC1 + other, e.path().wstring()); break; }
        } catch (const std::exception &) {}
    refresh();
}

static void build() {
    working = true;
    SetFocus(item(DETAILS));   // the button is about to be switched off
    options.disc1 = text(DISC1); options.disc2 = text(DISC2);
    set(DETAILS, L"");
    refresh(L"Starting");
    std::thread([o = options] {
        wstring *error = nullptr;
        try { setup(o, [](const wstring &s) { PostMessageW(top, LINE, 0, (LPARAM) new wstring(s)); }); }
        catch (const Stop &e) { error = new wstring(e.text); }
        catch (const std::exception &e) { error = new wstring(e.what(), e.what() + strlen(e.what())); }
        PostMessageW(top, FINISHED, 0, (LPARAM)error);
    }).detach();
}

static void line(wstring s) {
    if (s.starts_with(L"progress ") && s.size() > 14) {
        SendMessageW(item(BAR), PBM_SETPOS, (WPARAM)std::clamp((int)(wcstod(s.c_str() + 9, nullptr) * 100 + 0.5), 0, 100), 0);
        set(STATUS, s.substr(14));
        return;
    }
    for (size_t at = 0; (at = s.find(L'\n', at)) != wstring::npos; at += 2) s.replace(at, 1, L"\r\n");
    s += L"\r\n";
    HWND d = item(DETAILS);
    if (GetWindowTextLengthW(d) > 200000) set(DETAILS, text(DETAILS).substr(100000));
    int end = GetWindowTextLengthW(d);
    SendMessageW(d, EM_SETSEL, end, end);
    SendMessageW(d, EM_REPLACESEL, FALSE, (LPARAM)s.c_str());
}

static void start() {
    ShowWindow(top, SW_HIDE);
    std::thread([o = options] {   // the hidden window goes on answering Windows meanwhile
        int code = 0;
        wstring *error = nullptr;
        try { code = play(o); }
        catch (const Stop &e) { error = new wstring(e.text); }
        catch (const std::exception &e) { error = new wstring(e.what(), e.what() + strlen(e.what())); }
        PostMessageW(top, ENDED, (WPARAM)code, (LPARAM)error);
    }).detach();
}

static void open(const wchar_t *name) {
    fs::path p = fs::path(options.data) / name;
    std::error_code e;
    fs::create_directories(p, e);
    if (e) tell(top, windowsError(e.value()) + L" (" + p.wstring() + L")");
    else ShellExecuteW(top, L"explore", p.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

static void layout() {
    RECT r;
    GetClientRect(top, &r);
    int w = MulDiv(r.right, 96, dpi), h = MulDiv(r.bottom, 96, dpi);
    auto put = [](int id, int x, int y, int cx, int cy) { SetWindowPos(item(id), nullptr, px(x), px(y), px(cx), px(cy), SWP_NOZORDER); };
    put(INTRO, 16, 14, w - 32, 54);
    for (int i = 0; i < 2; i++) {
        put(LABEL1 + i, 16, 80 + 34 * i, 50, 20);
        put(DISC1 + i, 70, 76 + 34 * i, w - 196, 24);
        put(CHOOSE1 + i, w - 116, 75 + 34 * i, 100, 27);
    }
    put(GO, 16, 150, 140, 32);
    put(STATUS, 168, 157, w - 184, 20);
    put(BAR, 16, 192, w - 32, 18);
    put(DETAILS, 16, 222, w - 32, h - 262);
    put(TEXTURES, 16, h - 32, 150, 24);
    put(LOGS, 174, h - 32, 150, 24);
}

// The details box would keep Tab for itself and close the window with Esc.
static LRESULT CALLBACK detailsProc(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR) {
    LRESULT r = DefSubclassProc(h, m, w, l);
    return m == WM_GETDLGCODE ? r & ~(DLGC_WANTALLKEYS | DLGC_WANTTAB | DLGC_WANTMESSAGE) : r;
}

static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    static HWND focus = nullptr;   // where it was before another window came to the front
    switch (m) {
    case WM_ACTIVATE:
        if (LOWORD(w) == WA_INACTIVE) focus = GetFocus();
        else if (focus && IsChild(h, focus)) { SetFocus(focus); return 0; }
        break;
    case WM_SIZE: if (top) layout(); return 0;
    case WM_GETMINMAXINFO: ((MINMAXINFO *)l)->ptMinTrackSize = {px(560), px(440)}; return 0;
    case WM_CTLCOLORSTATIC: SetBkMode((HDC)w, TRANSPARENT); return (LRESULT)GetSysColorBrush(COLOR_BTNFACE);
    case WM_COMMAND:
        if (HIWORD(w) != BN_CLICKED) break;
        switch (LOWORD(w)) {
        case CHOOSE1: case CHOOSE2: choose(LOWORD(w) - CHOOSE1); return 0;
        case IDOK: if (!IsWindowEnabled(item(GO))) return 0; [[fallthrough]];
        case GO: if (ready) start(); else build(); return 0;
        case TEXTURES: open(L"textures"); return 0;
        case LOGS: open(L"logs"); return 0;
        }
        break;
    case LINE: { wstring *s = (wstring *)l; line(*s); delete s; return 0; }
    case FINISHED: {
        wstring *error = (wstring *)l;
        working = false;
        ready = !error;
        refresh(error ? L"Setup stopped. You can try again." : L"Done. Have fun!");
        if (error) { line(L"Setup failed: " + *error); MessageBoxW(h, error->c_str(), title, MB_OK | MB_ICONWARNING); delete error; }
        SetFocus(item(GO));
        return 0;
    }
    case ENDED: {
        wstring *error = (wstring *)l;
        if (error) { ShowWindow(h, SW_SHOW); tell(h, *error); delete error; }
        else { ended((int)w); DestroyWindow(h); }
        return 0;
    }
    case WM_CLOSE:
        if (working && MessageBoxW(h, L"Setup is not finished. Stop it? Next time it goes on with what is there.", title, MB_YESNO | MB_ICONQUESTION) != IDYES) return 0;
        DestroyWindow(h);
        return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

int window(const Options &o, int why) {
    options = o;
    if (!why)
        try { return ended(play(o)) ? 1 : 0; }
        catch (const Stop &e) {
            if (e.code == 123) { tell(nullptr, e.text); return e.code; }
            why = e.code;
        }
    INITCOMMONCONTROLSEX cc = {sizeof cc, ICC_STANDARD_CLASSES | ICC_PROGRESS_CLASS};
    InitCommonControlsEx(&cc);
    HDC dc = GetDC(nullptr);
    dpi = GetDeviceCaps(dc, LOGPIXELSX);
    ReleaseDC(nullptr, dc);
    NONCLIENTMETRICSW metrics = {sizeof metrics};
    SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof metrics, &metrics, 0);
    font = CreateFontIndirectW(&metrics.lfMessageFont);
    HINSTANCE me = GetModuleHandleW(nullptr);
    WNDCLASSW c = {};
    c.lpfnWndProc = proc; c.hInstance = me; c.lpszClassName = L"StarOcean3App"; c.hbrBackground = GetSysColorBrush(COLOR_BTNFACE); c.hCursor = LoadCursorW(nullptr, IDC_ARROW); c.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    RegisterClassW(&c);
    RECT r = {0, 0, px(640), px(430)};
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    int cx = r.right - r.left, cy = r.bottom - r.top;
    HWND h = CreateWindowExW(WS_EX_CONTROLPARENT, c.lpszClassName, title, WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, (GetSystemMetrics(SM_CXSCREEN) - cx) / 2, (GetSystemMetrics(SM_CYSCREEN) - cy) / 2, cx, cy, nullptr, nullptr, me, nullptr);
    auto add = [&](const wchar_t *kind, const wchar_t *caption, DWORD style, int id, DWORD ex = 0) {
        HWND x = CreateWindowExW(ex, kind, caption, WS_CHILD | WS_VISIBLE | style, 0, 0, 0, 0, h, (HMENU)(INT_PTR)id, me, nullptr);
        SendMessageW(x, WM_SETFONT, (WPARAM)font, TRUE);
    };
    add(L"STATIC", why == 122 ? L"This package was updated, so the game has to be built again. Your saves and settings are kept."
                 : why == 121 ? L"One of your disc images is no longer where it was. Choose both again."
                 : L"The game is built on your PC from your own two discs: USA versions, as .iso files. This takes about 15 minutes, needs an internet connection and about 5 GB of free space.", SS_NOPREFIX, INTRO);
    for (int i = 0; i < 2; i++) {
        add(L"STATIC", i ? L"Disc 2" : L"Disc 1", 0, LABEL1 + i);
        add(L"EDIT", L"", ES_READONLY | ES_AUTOHSCROLL | WS_TABSTOP, DISC1 + i, WS_EX_CLIENTEDGE);
        add(L"BUTTON", L"Choose...", WS_TABSTOP, CHOOSE1 + i);
    }
    add(L"BUTTON", L"Set up", WS_TABSTOP | BS_DEFPUSHBUTTON, GO);
    add(L"STATIC", L"", SS_ENDELLIPSIS | SS_NOPREFIX, STATUS);
    add(PROGRESS_CLASSW, L"", 0, BAR);
    add(L"EDIT", L"", ES_READONLY | ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL | WS_TABSTOP, DETAILS, WS_EX_CLIENTEDGE);
    add(L"BUTTON", L"HD textures folder", WS_TABSTOP, TEXTURES);
    add(L"BUTTON", L"Logs folder", WS_TABSTOP, LOGS);
    top = h;
    SendMessageW(item(DETAILS), EM_SETLIMITTEXT, 0, 0);
    SetWindowSubclass(item(DETAILS), detailsProc, 1, 0);
    layout();
    auto saved = readJson(fs::path(o.data) / L"built.json");
    wstring one = o.disc1.empty() ? saved["disc1"] : o.disc1, two = o.disc2.empty() ? saved["disc2"] : o.disc2;
    if (isFile(one)) set(DISC1, one);
    if (isFile(two)) set(DISC2, two);
    refresh(why == 121 ? L"" : nullptr);
    ShowWindow(h, SW_SHOWDEFAULT);
    SetFocus(item(IsWindowEnabled(item(GO)) ? GO : CHOOSE1));
    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0) > 0)
        if (!IsDialogMessageW(h, &m)) { TranslateMessage(&m); DispatchMessageW(&m); }
    return 0;
}
