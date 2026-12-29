// Builds the game from the player's own two disc images: the steps of scripts\src\Setup.cs, which says why each one is there.
#include "app.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <mutex>

static std::mutex lock;

static bool startsWith(const string &s, const char *with) { return _strnicmp(s.c_str(), with, strlen(with)) == 0; }

// The names in the top folder of an ISO 9660 image. False: not such an image.
static bool discFiles(const wstring &path, std::vector<string> &names) {
    HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) throw Stop{windowsError(GetLastError()) + L" (" + path + L")"};
    auto read = [&](long long at, void *to, DWORD n) {
        LARGE_INTEGER p; p.QuadPart = at;
        DWORD got = 0;
        return SetFilePointerEx(f, p, nullptr, FILE_BEGIN) && ReadFile(f, to, n, &got, nullptr) ? got : 0;
    };
    unsigned char b[2048];
    bool ok = read(16 * 2048, b, 2048) == 2048 && !memcmp(b + 1, "CD001", 5);
    if (ok) {
        unsigned where, size;
        memcpy(&where, b + 158, 4); memcpy(&size, b + 166, 4);
        std::vector<unsigned char> d(std::min(size, 65536u));
        size_t have = d.empty() ? 0 : read(where * 2048LL, d.data(), (DWORD)d.size());
        for (size_t at = 0; at + 33 < have;) {
            if (!d[at]) { at = (at / 2048 + 1) * 2048; continue; }
            if (at + 33 + d[at + 32] > have) break;
            names.emplace_back((char *)&d[at + 33], d[at + 32]);
            at += d[at];
        }
    }
    CloseHandle(f);
    return ok;
}
int discNumber(const wstring &path) {
    std::vector<string> names;
    if (!discFiles(path, names)) return 0;
    for (auto &n : names) if (startsWith(n, "SLUS_204.88")) return 1;
    for (auto &n : names) if (startsWith(n, "SLUS_208.91")) return 2;
    return 0;
}
static wstring checkDisc(const wstring &given, int number) {
    wstring what = L"disc " + std::to_wstring(number);
    if (!isFile(given)) throw Stop{what + L" not found: " + given};
    wstring path = fs::absolute(given).wstring();
    std::vector<string> names;
    if (!discFiles(path, names)) throw Stop{path + L" is not a plain .iso disc image."};
    if (discNumber(path) != number) throw Stop{path + L" is not " + what + L" (USA): it has no " + (number == 1 ? L"SLUS_204.88." : L"SLUS_208.91.")};
    return path;
}

struct Log {   // a text file, each line on the disk at once. A full drive must not stop the setup here: the step itself says so.
    HANDLE h;
    Log(const fs::path &p) : h(CreateFileW(p.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr)) {}
    ~Log() { if (h != INVALID_HANDLE_VALUE) CloseHandle(h); }
    void line(const wstring &s) { string t = utf8(s) + "\r\n"; DWORD n; if (h != INVALID_HANDLE_VALUE) WriteFile(h, t.data(), (DWORD)t.size(), &n, nullptr); }
};

struct Setup {
    wstring disc1, disc2;
    fs::path realData, data, engine, logs;
    Say line;
    Log *log = nullptr;
    wstring last;

    void say(const wstring &text) {
        std::lock_guard<std::mutex> g(lock);
        line(text);
        if (log) log->line(text);
    }
    void step(double at, const wstring &text) {
        wchar_t n[16];
        swprintf(n, 16, L"%.2f", at);
        wstring s = wstring(L"progress ") + n + L" " + text;
        if (s == last) return;
        last = s;
        say(s);
    }

    void run() {
        endWithMe();
        step(0.00, L"Checking the disc images");
        disc1 = checkDisc(disc1, 1);
        disc2 = checkDisc(disc2, 2);
        fs::create_directories(realData);
        data = shortWay(realData.wstring());
        logs = data / L"logs";
        fs::create_directories(logs);
        // two at once would undo each other's work
        HANDLE only = CreateFileW((data / L"setup.lock").c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_FLAG_DELETE_ON_CLOSE, nullptr);
        if (only == INVALID_HANDLE_VALUE) {
            DWORD e = GetLastError();
            throw Stop{e == ERROR_SHARING_VIOLATION || e == ERROR_ACCESS_DENIED ? L"Setup is already running for this folder." : windowsError(e) + L" (" + data.wstring() + L")"};
        }
        Log file(logs / L"setup.log");
        log = &file;
        try {
            if (data != realData) say(L"The data folder has a long path, so it is used through " + data.wstring());
            build();
        }
        catch (const Stop &e) { file.line(e.text); CloseHandle(only); throw; }
        catch (const fs::filesystem_error &e) { file.line(windowsError(e.code().value()) + L" (" + e.path1().wstring() + L")"); CloseHandle(only); throw; }
        catch (const std::exception &e) { file.line(wide(e.what())); CloseHandle(only); throw; }
        CloseHandle(only);
    }

    void build() {
        engine = data / L"engine";
        const wstring is = stamp();
        const fs::path stampFile = engine / L"so3-stamp.txt", wayFile = data / L"way.txt", tools = engine / L"tools\\portable";
        const bool have = isFile(stampFile) && trim(wide(readFile(stampFile))) == is;
        ULARGE_INTEGER space = {};
        if (!have && GetDiskFreeSpaceExW(data.c_str(), &space, nullptr, nullptr) && space.QuadPart < 5ull << 30) {
            wchar_t n[32];
            swprintf(n, 32, L"%.1f", space.QuadPart / 1073741824.0);
            throw Stop{wstring(L"Setup needs about 5 GB free on that drive; ") + n + L" GB are free."};
        }

        auto bare = [](wstring s) { while (!s.empty() && s.back() == L'\\') s.pop_back(); return s; };
        wstring way = isFile(wayFile) ? wide(readFile(wayFile)) : realData.wstring();
        if (!same(bare(trim(way)), bare(data.wstring()))) deleteTree(engine / L"build");
        writeFile(wayFile, utf8(data.wstring()));

        const fs::path game = engine / L"games\\so3", second = game / L"disc.iso", builtFile = data / L"built.json", entries = game / L"entries.txt";
        deleteSecondName(second, {disc1, readJson(builtFile)["disc1"]});

        if (!have) fetchEngine();
        installTools(tools, data / L"downloads", [this](const wstring &s) { say(s); },
                     [this](double at, const wstring &text) { step(0.08 + 0.22 * at, L"Getting the compiler and tools (300 MB): " + text); });
        if (!have) {
            step(0.30, L"Applying the Star Ocean 3 changes");
            wstring ceiling = data.wstring() + L";" + realData.wstring(), before = env(L"GIT_CEILING_DIRECTORIES");
            setEnv(L"GIT_CEILING_DIRECTORIES", &ceiling);   // never treat a repository around this folder as the target
            for (auto &p : patches())
                if (output(quote((tools / L"mingit\\cmd\\git.exe").wstring()) + L" apply --whitespace=nowarn " + quote(p.wstring()), engine, nullptr, [this](const wstring &s) { say(s); }))
                    throw Stop{p.filename().wstring() + L" does not apply."};
            setEnv(L"GIT_CEILING_DIRECTORIES", before.empty() ? nullptr : &before);
            if (!isFile(engine / L"runtime\\src\\disc_swap.cpp")) throw Stop{L"The Star Ocean 3 changes were not applied."};
            writeFile(stampFile, utf8(is));
        }

        fs::create_directories(game);
        if (!isFile(entries)) fs::copy_file(root / L"scripts\\entries.txt", entries);
        // The build script keeps the program of an earlier setup when it finds it: this one may use another image.
        deleteTree(game / L"disc");
        deleteFile(builtFile);   // written again when this setup is through
        // Their scripts take the zip away last: one still there means a setup that was stopped while unpacking, and half a library.
        for (auto z : {L"wgpu-native\\wgpu.zip", L"sdl2\\sdl2.zip", L"dxc\\dxc.zip"}) {
            fs::path zip = engine / L"third_party" / z;
            if (isFile(zip)) deleteTree(zip.parent_path());
        }

        step(0.32, L"Translating and building the game (several minutes)");
        compile(tools, logs / L"build.log");
        if (!isFile(engine / L"build\\native-so3\\ps2run.exe")) throw Stop{L"The build made no program; see " + (logs / L"build.log").wstring()};
        deleteSecondName(second, {disc1});   // the game plays from the player's own file

        warmUp(is, game);
        writeFile(builtFile, "{\"disc1\":" + jsonText(disc1) + ",\"disc2\":" + jsonText(disc2) + ",\"engine\":" + jsonText(is) + "}");
        std::error_code e;
        fs::create_directories(data / L"textures", e);   // for the player's HD textures; play makes it as well
        step(1.00, L"Done");
    }

    static void moveKept(const fs::path &from, const fs::path &to) {
        for (auto k : {L"tools\\portable", L"games\\so3\\vu0", L"games\\so3\\vu1", L"games\\so3\\vu1-live", L"games\\so3\\ee-live", L"games\\so3\\iop-live"}) {
            if (!isFolder(from / k) || isFolder(to / k)) continue;
            fs::create_directories((to / k).parent_path());
            moveTree(from / k, to / k);
        }
    }
    void fetchEngine() {
        step(0.02, L"Downloading ps2-native-recomp");
        const fs::path zip = data / L"engine.zip", fresh = data / L"engine-new", wait = data / L"engine-kept";
        deleteTree(fresh);
        download(L"https://github.com/exoteric33/ps2-native-recomp/archive/" + commit() + L".zip", zip, 0,
                 [this](long long n) { step(0.02, L"Downloading ps2-native-recomp (" + std::to_wstring(n / 5000000 * 5) + L" MB)"); }, [this](const wstring &s) { say(s); });
        step(0.05, L"Unpacking ps2-native-recomp");
        try { unpack(zip, fresh, 1); }
        catch (const Stop &e) {
            if (e.code != -2) throw;
            deleteFile(zip);
            throw Stop{L"The download of ps2-native-recomp was damaged. Run setup again."};
        }
        deleteFile(zip);
        if (isFolder(engine)) { moveKept(engine, wait); deleteTree(engine); }
        moveTree(fresh, engine);
        if (isFolder(wait)) { moveKept(wait, engine); deleteTree(wait); }
    }

    void compile(const fs::path &tools, const fs::path &logFile) {
        // Only Windows itself and the tools: a CXX or PYTHONHOME of this PC must not reach the build.
        static const wchar_t *allowed[] = {L"SystemRoot", L"SystemDrive", L"windir", L"ComSpec", L"PATHEXT", L"TEMP", L"TMP", L"USERNAME", L"USERPROFILE", L"APPDATA", L"LOCALAPPDATA",
            L"ProgramData", L"ProgramFiles", L"ProgramFiles(x86)", L"ProgramW6432", L"CommonProgramFiles", L"CommonProgramFiles(x86)", L"CommonProgramW6432", L"ALLUSERSPROFILE", L"PUBLIC",
            L"HOMEDRIVE", L"HOMEPATH", L"OS", L"NUMBER_OF_PROCESSORS", L"PROCESSOR_ARCHITECTURE", L"PROCESSOR_IDENTIFIER", L"PROCESSOR_LEVEL", L"PROCESSOR_REVISION", L"COMPUTERNAME",
            L"DriverData", L"PS2_JOBS"};
        std::vector<std::pair<wstring, wstring>> set;
        wchar_t *mine = GetEnvironmentStringsW();
        for (wchar_t *v = mine; *v; v += wcslen(v) + 1) {
            wstring s = v;
            size_t eq = s.find(L'=', 1);
            if (eq == wstring::npos) continue;
            for (auto a : allowed) if (same(s.substr(0, eq), a)) set.emplace_back(s.substr(0, eq), s.substr(eq + 1));
        }
        FreeEnvironmentStringsW(mine);
        wstring path;
        for (auto d : {L"llvm-mingw\\bin", L"cmake\\bin", L"ninja", L"python", L"mingit\\cmd", L"mingit\\usr\\bin", L"busybox"}) path += (tools / d).wstring() + L";";
        wchar_t system[MAX_PATH];
        GetSystemDirectoryW(system, MAX_PATH);
        set.emplace_back(L"PATH", path + system);
        wstring forward = disc1;
        std::replace(forward.begin(), forward.end(), L'\\', L'/');
        set.emplace_back(L"SO3_DISC1", forward);

        Log build(logFile);
        double at = 0.32;
        int code = output(quote((tools / L"mingit\\usr\\bin\\bash.exe").wstring()) + L" -c " + quote(L"exec bash scripts/port.sh so3 \"$SO3_DISC1\" --native-only --no-explore"), engine, &set,
            [&](const wstring &text) {
                build.line(text);
                say(text);
                int n, of;
                if (text.empty() || text[0] != L'[' || swscanf_s(text.c_str(), L"[%d/%d]", &n, &of) != 2) return;
                double now = std::round((0.33 + 0.27 * n / std::max(1, of)) * 100) / 100;
                if (now != at) step(at = now, L"Building the game");
            });
        if (code) throw Stop{L"The build failed; see " + logFile.wstring()};
    }

    // It only fills the translation cache: when it fails or runs out of time, the game translates the rest while it is played.
    void warmUp(const wstring &is, const fs::path &game) {
        const wstring text = L"Preparing the first scenes (up to ten minutes)";
        const fs::path mark = engine / L"so3-warm.txt", route = root / L"scripts\\warmup.txt", card = logs / L"warmup.ps2", shaders = logs / L"gs-cache", own = data / L"saves\\gs-cache";
        const wstring warm = is + L" " + sha256(route);
        if (isFile(mark) && trim(wide(readFile(mark))) == warm) return;
        step(0.62, text);
        std::vector<wstring> args = {L"--disc", disc1, L"--disc2", disc2, L"--game-dir", game.wstring(), L"--memcard", card.wstring(), L"--frames", L"30000", L"--no-record"};
        wstring presses = wide(readFile(route));
        for (size_t a = 0; a < presses.size();) {
            size_t b = std::min(presses.find(L'\n', a), presses.size());
            wstring press = trim(presses.substr(a, b - a));
            if (!press.empty()) { args.push_back(L"--press"); args.push_back(press); }
            a = b + 1;
        }
        std::vector<std::pair<const wchar_t *, wstring>> before;
        const wstring one = L"1", gs = L"pcsx2";
        for (auto &v : std::vector<std::pair<const wchar_t *, const wstring *>>{{L"PS2_EE_LIVE", &one}, {L"PS2_VU_LIVE", &one}, {L"PS2_IOP_LIVE", &one}, {L"PS2_GS", &gs}, {L"PS2_TEX_PACK", nullptr}}) {
            before.emplace_back(v.first, env(v.first));
            setEnv(v.first, v.second);
        }
        auto trouble = [&](const wstring &why) { say(L"The warm-up did not run: " + why); };
        try {
            if (isFolder(own)) {
                deleteTree(shaders);
                fs::create_directories(shaders);
                for (auto &e : fs::directory_iterator(own)) if (e.is_regular_file()) fs::copy_file(e.path(), shaders / e.path().filename());
            }
            Child run(engine / L"build\\native-so3\\ps2run.exe", args, engine, logs / L"warmup-out.log", logs / L"warmup.log");
            auto start = std::chrono::steady_clock::now();
            bool late = false;
            while (!run.wait(5000)) {
                double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
                if (s > 900) { late = true; run.kill(); break; }   // a slow PC: what is done by now is kept, that will do
                step(0.62 + 0.35 * (1 - std::exp(-s / 250)), text);
            }
            if (late || run.code() == 0) writeFile(mark, utf8(warm));
            else say(L"The warm-up stopped early (code " + std::to_wstring(run.code()) + L"); the game will translate the rest while you play. See " + (logs / L"warmup.log").wstring());
        }
        catch (const Stop &e) { trouble(e.text); }
        catch (const fs::filesystem_error &e) { trouble(windowsError(e.code().value())); }
        for (auto &v : before) setEnv(v.first, v.second.empty() ? nullptr : &v.second);
        std::error_code e;
        fs::remove(card, e);
        fs::remove(card.wstring() + L".lock", e);
        // The shaders made on the way are of use in the game as well: the new file holds the player's own ones, too (copied before the start).
        try {
            if (!isFolder(shaders)) return;
            fs::create_directories(own);
            for (auto &f : fs::directory_iterator(shaders)) {
                if (!f.is_regular_file()) continue;
                fs::path fresh = own.wstring() + L".new", to = own / f.path().filename();
                retry([&] { fs::copy_file(f.path(), fresh, fs::copy_options::overwrite_existing); });
                deleteFile(to);
                moveTree(fresh, to);
            }
        } catch (const fs::filesystem_error &x) { say(L"The shaders were not copied: " + windowsError(x.code().value())); }
    }
};

void setup(const Options &o, const Say &line) {
    Setup s;
    s.disc1 = o.disc1; s.disc2 = o.disc2; s.realData = o.data; s.line = line;
    try { s.run(); }
    catch (const fs::filesystem_error &e) { throw Stop{windowsError(e.code().value()) + (e.path1().empty() ? L"" : L" (" + e.path1().wstring() + L")")}; }
    catch (const std::bad_alloc &) { throw Stop{L"Not enough memory."}; }
}
