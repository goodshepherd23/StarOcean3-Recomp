// Downloads, zip files, and the compiler and tools: each one official file with a pinned SHA-256, the same as in scripts\src\Tools.cs.
#include "app.h"
#include "inflate.hpp"
#include <winhttp.h>
#include <algorithm>
#include <array>
#include <cstring>
#include <memory>

struct Internet { HINTERNET h; Internet(HINTERNET x) : h(x) { if (!h) throw Stop{windowsError(GetLastError()), -1}; } ~Internet() { WinHttpCloseHandle(h); } };   // code -1: worth another try
struct Out {
    HANDLE h;
    Out(const fs::path &p, bool append) : h(CreateFileW(p.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, append ? OPEN_EXISTING : CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr)) {
        if (h == INVALID_HANDLE_VALUE) { DWORD e = GetLastError(); throw Stop{windowsError(e) + L" (" + p.wstring() + L")", -1}; }
        if (append) SetFilePointer(h, 0, nullptr, FILE_END);
    }
    ~Out() { CloseHandle(h); }
    void write(const void *p, size_t n) {
        DWORD w;
        for (const char *c = (const char *)p; n; c += w, n -= w)
            if (!WriteFile(h, c, (DWORD)std::min<size_t>(n, 1 << 26), &w, nullptr) || !w) throw Stop{windowsError(GetLastError())};
    }
};
static long long sizeOf(const fs::path &p) { std::error_code e; auto n = fs::file_size(p, e); return e ? 0 : (long long)n; }

static void once(const wstring &url, const fs::path &file, long long size, const std::function<void(long long)> &at) {
    fs::path part = file.wstring() + L".part";
    long long have = sizeOf(part);
    if (size == 0 || have > size) { deleteFile(part); have = 0; }
    if (size == 0 || have < size) {
        URL_COMPONENTS u = {sizeof u};
        wchar_t host[256], path[2048];
        u.lpszHostName = host; u.dwHostNameLength = 256; u.lpszUrlPath = path; u.dwUrlPathLength = 2048;
        if (!WinHttpCrackUrl(url.c_str(), 0, 0, &u)) throw Stop{windowsError(GetLastError())};
        Internet session(WinHttpOpen(L"star-ocean-3-recomp-setup", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, nullptr, nullptr, 0));
        WinHttpSetTimeouts(session.h, 60000, 60000, 60000, 60000);
        DWORD tls = WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2 | 0x00002000 /* TLS 1.3 */;
        if (!WinHttpSetOption(session.h, WINHTTP_OPTION_SECURE_PROTOCOLS, &tls, sizeof tls)) { tls = WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2; WinHttpSetOption(session.h, WINHTTP_OPTION_SECURE_PROTOCOLS, &tls, sizeof tls); }
        Internet connect(WinHttpConnect(session.h, host, u.nPort, 0));
        Internet request(WinHttpOpenRequest(connect.h, L"GET", path, nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, u.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0));
        DWORD logon = WINHTTP_AUTOLOGON_SECURITY_LEVEL_MEDIUM;
        WinHttpSetOption(request.h, WINHTTP_OPTION_AUTOLOGON_POLICY, &logon, sizeof logon);
        wstring range = L"Range: bytes=" + std::to_wstring(have) + L"-";
        if (!WinHttpSendRequest(request.h, have ? range.c_str() : nullptr, (DWORD)-1, nullptr, 0, 0, 0) || !WinHttpReceiveResponse(request.h, nullptr)) throw Stop{windowsError(GetLastError()), -1};
        DWORD status = 0, n = sizeof status;
        WinHttpQueryHeaders(request.h, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &status, &n, nullptr);
        if (status != 200 && status != 206) throw Stop{L"The server answered with error " + std::to_wstring(status) + L".", -1};
        long long want = size;
        wchar_t length[32];
        n = sizeof length;
        if (!want && WinHttpQueryHeaders(request.h, WINHTTP_QUERY_CONTENT_LENGTH, nullptr, length, &n, nullptr)) want = _wtoi64(length);
        bool goOn = have && status == 206;
        if (!goOn) have = 0;
        Out to(part, goOn);
        std::vector<char> b(1 << 17);
        for (;;) {
            DWORD got = 0;
            if (!WinHttpReadData(request.h, b.data(), (DWORD)b.size(), &got)) throw Stop{windowsError(GetLastError()), -1};
            if (!got) break;
            to.write(b.data(), got);
            at(have += got);
        }
        if (want > 0 && have < want) throw Stop{L"The connection ended early (" + std::to_wstring(have) + L" of " + std::to_wstring(want) + L" bytes).", -1};
    }
    deleteFile(file);
    moveTree(part, file);
}

// Downloads to a file: five tries, each going on with what is there already. size 0: not known before.
void download(const wstring &url, const fs::path &file, long long size, const std::function<void(long long)> &at, const Say &say) {
    for (int attempt = 1;; attempt++) {
        try { once(url, file, size, at); return; }
        catch (const Stop &e) {
            if (e.code != -1) throw;
            if (attempt == 5) throw Stop{L"Could not download " + url + L"\n" + e.text};
            say(L"  " + e.text);
            say(L"  trying again in 5 seconds (try " + std::to_wstring(attempt + 1) + L" of 5)");
            Sleep(5000);
        }
    }
}

struct Mapped {   // a file as memory
    HANDLE f = INVALID_HANDLE_VALUE, m = nullptr;
    const unsigned char *p = nullptr;
    size_t n = 0;
    Mapped(const fs::path &file) {
        f = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        n = (size_t)sizeOf(file);
        if (f != INVALID_HANDLE_VALUE && n) m = CreateFileMappingW(f, nullptr, PAGE_READONLY, 0, 0, nullptr);
        if (m) p = (const unsigned char *)MapViewOfFile(m, FILE_MAP_READ, 0, 0, 0);
        if (!p) { close(); throw Stop{L"Cannot read " + file.wstring()}; }
    }
    void close() { if (p) UnmapViewOfFile(p); if (m) CloseHandle(m); if (f != INVALID_HANDLE_VALUE) CloseHandle(f); }
    ~Mapped() { close(); }
};
static unsigned crc32(const unsigned char *p, size_t n) {
    static const auto table = [] {
        std::array<unsigned, 256> t{};
        for (unsigned i = 0; i < 256; i++) { unsigned c = i; for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1; t[i] = c; }
        return t;
    }();
    unsigned c = ~0u;
    while (n--) c = table[(c ^ *p++) & 255] ^ (c >> 8);
    return ~c;
}

// Every file of a zip, without the first strip folders of its names. File times are not set: some drives refuse them.
void unpack(const fs::path &zip, const fs::path &into, int strip) {
    Mapped z(zip);
    Stop damaged{zip.wstring() + L" is damaged."};
    damaged.code = -2;
    auto u16 = [&](size_t a) -> unsigned { if (a > z.n || z.n - a < 2) throw damaged; return z.p[a] | z.p[a + 1] << 8; };
    auto u32 = [&](size_t a) -> unsigned { return u16(a) | u16(a + 2) << 16; };
    if (z.n < 22) throw damaged;
    size_t end = z.n - 22, least = z.n > 65557 ? z.n - 65557 : 0;
    while (u32(end) != 0x06054b50) if (end-- == least) throw damaged;
    size_t at = u32(end + 16);
    std::vector<unsigned char> room;
    wstring made;
    for (unsigned count = u16(end + 10); count; count--) {
        if (u32(at) != 0x02014b50) throw damaged;
        unsigned flags = u16(at + 8), method = u16(at + 10), crc = u32(at + 16), nameSize = u16(at + 28);
        size_t packed = u32(at + 20), full = u32(at + 24), local = u32(at + 42);
        if (at + 46 + nameSize > z.n) throw damaged;
        string raw((const char *)z.p + at + 46, nameSize);
        at += 46 + nameSize + u16(at + 30) + u16(at + 32);
        wstring name;
        if (flags & 0x800) name = wide(raw);
        else { name.resize(raw.size()); name.resize(MultiByteToWideChar(437, 0, raw.data(), (int)raw.size(), name.data(), (int)name.size())); }
        std::replace(name.begin(), name.end(), L'/', L'\\');
        wstring all = name;
        for (int i = 0; i < strip; i++) { size_t s = name.find(L'\\'); name = s == wstring::npos ? L"" : name.substr(s + 1); }
        if (name.empty() || name.back() == L'\\') continue;
        bool outside = name[0] == L'\\' || name.find(L':') != wstring::npos;
        for (auto &part : fs::path(name)) if (part == L"..") outside = true;
        if (outside) throw Stop{zip.wstring() + L" holds a file outside its folder (" + all + L"); not unpacked."};
        if (u32(local) != 0x04034b50) throw damaged;
        size_t from = local + 30 + u16(local + 26) + u16(local + 28);
        if (from > z.n || packed > z.n - from) throw damaged;
        const unsigned char *data = z.p + from;
        if (method == 8) {
            room.resize(std::max<size_t>(full, 1));
            size_t got = 0;
            const char *why = nullptr;
            if (!ps2::inflate_raw(z.p + from, packed, room.data(), full, &got, &why) || got != full) throw damaged;
            data = room.data();
        }
        else if (method || packed != full) throw damaged;
        if (crc32(data, full) != crc) throw damaged;
        fs::path to = into / name;
        if (to.parent_path() != made) { fs::create_directories(to.parent_path()); made = to.parent_path(); }
        Out(to, false).write(data, full);
    }
}

struct Tool { const wchar_t *name, *title; long long size; wstring url; const wchar_t *sha256, *top, *probe, *check; bool applets; };
static const wchar_t *applets[] = {L"ln", L"realpath", L"sha256sum", L"sha1sum", L"md5sum", L"cksum", L"sleep", L"tee", L"stat", L"seq", L"nproc"};

static std::vector<Tool> list() {
    // The Unicode build of BusyBox takes any file name but does not start on a Windows before 10 version 1903 (build 18362).
    wchar_t build[32] = L"0";
    DWORD n = sizeof build;
    RegGetValueW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion", L"CurrentBuildNumber", RRF_RT_REG_SZ, nullptr, build, &n);
    bool u = _wtoi(build) >= 18362;
    return {
        {L"llvm-mingw", L"llvm-mingw 20260908 (clang)", 190677197, L"https://github.com/mstorsjo/llvm-mingw/releases/download/20260908/llvm-mingw-20260908-ucrt-x86_64.zip",
         L"1bcf74d06b724aeecaa6412ca85f5b26fb1da770e7cdcefa9263c9c5c3ad34b6", L"llvm-mingw-20260908-ucrt-x86_64", L"bin\\clang++.exe", L"--version", false},
        {L"cmake", L"CMake 4.4.4", 54400562, L"https://github.com/Kitware/CMake/releases/download/v4.4.4/cmake-4.4.4-windows-x86_64.zip",
         L"bace36e94b31c68ab6fa295f26dfa11219e0701cf7c94b0284a7d1cb13dac536", L"cmake-4.4.4-windows-x86_64", L"bin\\cmake.exe", L"--version", false},
        {L"ninja", L"Ninja 1.13.2", 291570, L"https://github.com/ninja-build/ninja/releases/download/v1.13.2/ninja-win.zip",
         L"07fc8261b42b20e71d1720b39068c2e14ffcee6396b76fb7a795fb460b78dc65", L"", L"ninja.exe", L"--version", false},
        {L"python", L"Python 3.13.16", 11439094, L"https://www.python.org/ftp/python/3.13.16/python-3.13.16-embed-amd64.zip",
         L"97dae5274cc54867065e8d5a3226e48c35017ed332a0fdb0e27d5b5821961297", L"", L"python.exe", L"-I --version", false},
        {L"mingit", L"MinGit 2.56.0.2", 39806486, L"https://github.com/git-for-windows/git/releases/download/v2.56.0.windows.2/MinGit-2.56.0.2-64-bit.zip",
         L"da35e72aa21c005a5a0d298cfbae110bc1609a815730ea0dde84b01a1b3cd3be", L"", L"usr\\bin\\sh.exe", L"--version", false},
        {L"busybox", L"BusyBox FRP-6075", u ? 675840 : 719360, wstring(L"https://frippery.org/files/busybox/busybox-w64") + (u ? L"u" : L"") + L"-FRP-6075-g169694ebd.exe",
         u ? L"6e263d154d8548d1eb936f65d1d8312c80df31c45974e48d6335e4dcc0f4f34c" : L"07bb1e5b095b00d68a695481f9240879f33c5724b40aa2308f999d54ed78f075", L"", L"busybox.exe", L"--help", true},
    };
}

void installTools(const fs::path &dir, const fs::path &byHand, const Say &say, const std::function<void(double, const wstring &)> &step) {
    auto mark = [](const Tool &t) {
        wstring m = t.sha256;
        if (t.applets) for (auto a : applets) m += (a == applets[0] ? L" " : L",") + wstring(a);
        return m;
    };
    std::vector<Tool> todo;
    long long total = 0, done = 0;
    for (auto &t : list()) {
        fs::path m = dir / t.name / L".installed";
        if (isFile(m) && trim(wide(readFile(m))) == mark(t) && isFile(dir / t.name / t.probe)) continue;
        todo.push_back(t);
        total += t.size;
    }
    fs::path archives = dir / L"downloads", scratch = dir / L".unpack";
    fs::create_directories(archives);
    for (auto &t : todo) {
        wstring name = t.url.substr(t.url.rfind(L'/') + 1);
        fs::path file = archives / name, hand = byHand / name, target = dir / t.name, made = scratch;
        say(wstring(t.title) + L": " + std::to_wstring((t.size + 500000) / 1000000) + L" MB");
        for (int attempt = 1;; attempt++) {
            if (!isFile(file)) {
                if (attempt == 1 && isFile(hand)) { say(L"  using the file you saved by hand: " + hand.wstring()); fs::copy_file(hand, file); }
                else
                    try { download(t.url, file, t.size, [&](long long n) { step((double)(done + n) / total, L"downloading " + wstring(t.title)); }, say); }
                    catch (const Stop &e) {
                        throw Stop{e.text + L"\nCheck the internet connection and run setup again; it goes on where it stopped.\nTo get the file by hand: open " + t.url +
                                   L" in a browser, save it as " + name + L" in the folder " + byHand.wstring() + L" and run setup again."};
                    }
            }
            if (same(sha256(file), t.sha256)) break;
            deleteFile(file);
            if (attempt == 2) throw Stop{name + L" is not the file it should be (wrong SHA-256), so it was deleted and not used. A damaged download or a proxy that changes files can cause this. Run setup again."};
            say(L"  checksum does not match: downloading it once more");
        }
        done += t.size;
        deleteTree(scratch);
        fs::create_directories(scratch);
        if (t.applets) {
            fs::copy_file(file, scratch / L"busybox.exe");
            for (auto a : applets) fs::copy_file(file, scratch / (wstring(a) + L".exe"));
        }
        else {
            step((double)done / total, L"unpacking " + wstring(t.title));
            unpack(file, scratch, 0);
            if (*t.top) made = scratch / t.top;
        }
        if (!isFile(made / t.probe)) throw Stop{name + L" was unpacked, but " + t.probe + L" is not in it. A virus scanner may have taken it away."};
        // MinGit has bash as sh.exe only; the same program behaves as bash when it is called bash.
        if (!wcscmp(t.name, L"mingit")) fs::copy_file(made / L"usr\\bin\\sh.exe", made / L"usr\\bin\\bash.exe", fs::copy_options::overwrite_existing);
        deleteTree(target);
        moveTree(made, target);
        deleteTree(scratch);
        fs::path exe = target / t.probe;
        wstring what;
        try { int c = output(quote(exe.wstring()) + L" " + t.check, target, nullptr, [](const wstring &) {}); if (c) what = L"exit code " + std::to_wstring(c); }
        catch (const Stop &e) { what = e.text; }
        if (!what.empty()) throw Stop{wstring(t.title) + L" was unpacked but does not start (" + what + L"): " + exe.wstring() + L"\nA virus scanner may be blocking it."};
        writeFile(target / L".installed", utf8(mark(t)));
        deleteFile(file);
    }
    std::error_code e;
    fs::remove(archives, e);   // only when it is empty
}
