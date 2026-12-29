#include "app.h"
#include <shellapi.h>

fs::path root;

Options Options::read(const std::vector<wstring> &args) {
    Options o;
    for (size_t i = 0; i < args.size(); i++) {
        const wstring &a = args[i];
        wstring *to = nullptr;
        for (auto &k : {std::pair<const wchar_t *, wstring *>{L"--disc1", &o.disc1}, {L"--disc2", &o.disc2}, {L"--data", &o.data}}) {
            size_t n = wcslen(k.first);
            if (a.size() >= n && same(a.substr(0, n), k.first) && (a.size() == n || a[n] == L'=')) {
                to = k.second;
                *to = a.size() > n ? a.substr(n + 1) : i + 1 < args.size() ? args[++i] : L"";
                while (!to->empty() && to->back() == L'"') to->pop_back();
                while (!to->empty() && to->front() == L'"') to->erase(0, 1);
                break;
            }
        }
        if (to) continue;
        if (a == L"--prepare") o.prepare = true;
        else if (a != L"--play") o.extra.push_back(a);
    }
    if (o.data.empty()) o.data = (root / L"data").wstring();
    for (auto v : {&o.data, &o.disc1, &o.disc2}) if (v->find(L'"') != wstring::npos) throw Stop{L"A quoted folder or file name must not end with a backslash.", 2};
    wchar_t full[32768];
    DWORD n = GetFullPathNameW(o.data.c_str(), 32768, full, nullptr);
    if (!n || n >= 32768) throw Stop{L"Not a usable folder: " + o.data, 2};
    o.data = full;
    // short names (JOHNDO~1) in full, as far as the folder is there already
    for (fs::path have = o.data, rest; o.data.find(L'~') != wstring::npos && have.has_relative_path(); rest = rest.empty() ? have.filename() : have.filename() / rest, have = have.parent_path())
        if ((n = GetLongPathNameW(have.c_str(), full, 32768)) && n < 32768) { o.data = (rest.empty() ? fs::path(full) : full / rest).wstring(); break; }
    // The build tools read these characters as separators.
    if (o.data.find_first_of(L";%[]") != wstring::npos || o.data.starts_with(L"\\\\"))
        throw Stop{L"Cannot use the folder " + o.data + L" : it must be on a local drive and have none of ; % [ ] in its path.", 2};
    return o;
}

// Starts the built game and waits for it. Stops with the exit code that says why it cannot.
int play(Options o) {
    const wstring again = L"\nStarOcean3.cmd --prepare --disc1=\"<disc 1 .iso>\" --disc2=\"<disc 2 .iso>\"";
    fs::path data = o.data;
    try { if (isFolder(data)) data = shortWay(o.data); } catch (const Stop &) {}   // no short way: a built game starts from its own folder
    const fs::path engine = data / L"engine", exe = engine / L"build\\native-so3\\ps2run.exe", builtFile = data / L"built.json", stampFile = engine / L"so3-stamp.txt",
                   saves = data / L"saves", logs = data / L"logs", textures = data / L"textures";
    if (!isFile(builtFile) || !isFile(exe)) throw Stop{L"The game is not built yet." + again, 120};
    if (!isFile(stampFile) || trim(wide(readFile(stampFile))) != stamp()) throw Stop{L"This package was updated after the game was built. Run setup again (saves are kept)." + again, 122};
    auto saved = readJson(builtFile);
    if (o.disc1.empty()) o.disc1 = saved["disc1"];
    if (o.disc2.empty()) o.disc2 = saved["disc2"];
    for (auto d : {&o.disc1, &o.disc2}) {
        if (!isFile(*d)) throw Stop{L"Disc image not found: " + *d + L"\nSet the game up again with both images.", 121};
        *d = fs::absolute(*d).wstring();   // the game starts in another folder
    }
    wstring why;
    try {
        fs::create_directories(saves);
        fs::create_directories(logs);
        // HD textures made for PCSX2: whatever the player unpacks into this folder, subfolders included. PS2_TEX_PACK set by hand goes first.
        std::error_code e;
        fs::create_directories(textures, e);
        fs::directory_iterator in(textures, e);
        const wstring pack = textures.wstring();
        if (env(L"PS2_TEX_PACK").empty() && !e && in != fs::directory_iterator()) setEnv(L"PS2_TEX_PACK", &pack);
        // keys.ini: the first line lets the engine add its commented defaults; the second picks PCSX2's renderer.
        const fs::path keys = saves / L"keys.ini";
        try { if (!isFile(keys)) writeFile(keys, "# written by the app before the first start\r\nrenderer = pcsx2\r\n"); }
        catch (const Stop &) { if (!isFile(keys)) throw; }   // a second start at the same moment writes it
        std::vector<wstring> args = {L"--disc", o.disc1, L"--disc2", o.disc2, L"--window", L"--game-dir", (engine / L"games\\so3").wstring(),
                                     L"--memcard", (saves / L"StarOcean3.ps2").wstring(), L"--no-record"};
        args.insert(args.end(), o.extra.begin(), o.extra.end());
        Child game(exe, args, engine, logs / L"game-out.log", logs / L"game.log");
        game.wait(INFINITE);
        return game.code();
    }
    catch (const Stop &e) { why = e.text; }
    catch (const fs::filesystem_error &e) { why = windowsError(e.code().value()) + L" (" + e.path1().wstring() + L")"; }
    try { writeFile(logs / L"launch.log", utf8(why)); } catch (const Stop &) {}
    throw Stop{L"The game could not be started: " + why, 123};
}

// Where text goes when this was started with arguments: a launcher's pipe or file (UTF-8), or the console of a command line.
static HANDLE out = nullptr;
static bool console = false;
static void print(const wstring &s) {
    DWORD n;
    if (console) { wstring t = s + L"\r\n"; WriteConsoleW(out, t.data(), (DWORD)t.size(), &n, nullptr); }
    else if (out) { string t = utf8(s) + "\r\n"; WriteFile(out, t.data(), (DWORD)t.size(), &n, nullptr); }
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32);
    wchar_t me[32768];
    GetModuleFileNameW(nullptr, me, 32768);
    root = fs::path(me).parent_path();
    int n;
    wchar_t **v = CommandLineToArgvW(GetCommandLineW(), &n);
    std::vector<wstring> args(v + 1, v + n);
    LocalFree(v);

    if (!args.empty()) {
        out = GetStdHandle(STD_OUTPUT_HANDLE);
        const bool parent = AttachConsole(ATTACH_PARENT_PROCESS);   // also with a pipe: Ctrl+C there must end this, too
        if (!out || out == INVALID_HANDLE_VALUE || GetFileType(out) == FILE_TYPE_UNKNOWN) {
            out = nullptr;
            if (parent) out = CreateFileW(L"CONOUT$", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
            if (out == INVALID_HANDLE_VALUE) out = nullptr;
        }
        DWORD mode;
        console = out && GetConsoleMode(out, &mode);
    }
    Options o;
    try {
        if (!isFile(root / L"scripts\\engine.txt") || !isFolder(root / L"patches"))
            throw Stop{L"StarOcean3-App.exe belongs in the folder of Star Ocean 3 Recomp, beside StarOcean3.cmd.", 1};
        // Raised with every change to the steps in here: an app of another version would build the new package in the old way.
        const fs::path version = root / L"scripts\\app-version.txt";
        if (!isFile(version) || trim(wide(readFile(version))) != L"1")
            throw Stop{L"StarOcean3-App.exe is of another version than this package. Download the one that belongs to it, or delete StarOcean3-App.exe to use the C# version.", 1};
        o = Options::read(args);
        if (args.empty()) return window(o, 0);
        if (!o.prepare) return play(o);
        if (o.disc1.empty() || o.disc2.empty()) throw Stop{L"Usage: StarOcean3.cmd --prepare --disc1=\"<disc 1 .iso>\" --disc2=\"<disc 2 .iso>\"", 2};
        try { setup(o, print); return 0; }
        catch (const Stop &e) { print(L"Setup failed: " + e.text); if (!out) tell(nullptr, e.text); return 1; }
    }
    catch (const Stop &e) {
        if (args.empty() || !out) tell(nullptr, e.text);
        print(e.text);
        return e.code;
    }
    catch (const std::exception &e) {
        wstring s(e.what(), e.what() + strlen(e.what()));
        if (args.empty() || !out) tell(nullptr, s);
        print(s);
        return 1;
    }
}
