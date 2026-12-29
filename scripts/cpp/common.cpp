#include "app.h"
#include <bcrypt.h>
#include <shlobj.h>
#include <algorithm>
#include <cwctype>

wstring wide(const string &s) {
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    wstring w(n, 0);
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), w.data(), n);
    return w;
}
string utf8(const wstring &w) {
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    string s(n, 0);
    WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), s.data(), n, nullptr, nullptr);
    return s;
}
wstring lower(const wstring &s) {
    if (s.empty()) return s;
    wstring r(s.size(), 0);
    LCMapStringEx(LOCALE_NAME_INVARIANT, LCMAP_LOWERCASE, s.data(), (int)s.size(), r.data(), (int)r.size(), nullptr, nullptr, 0);
    return r;
}
bool same(const wstring &a, const wstring &b) { return CompareStringOrdinal(a.data(), (int)a.size(), b.data(), (int)b.size(), TRUE) == CSTR_EQUAL; }
wstring trim(const wstring &s) {
    size_t a = 0, b = s.size();
    while (a < b && (iswspace(s[a]) || s[a] == 0xFEFF)) a++;
    while (b > a && iswspace(s[b - 1])) b--;
    return s.substr(a, b - a);
}
wstring windowsError(DWORD code) {
    wchar_t *t = nullptr;
    HMODULE from = code >= 12000 && code < 12200 ? GetModuleHandleW(L"winhttp.dll") : nullptr;
    DWORD n = FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_IGNORE_INSERTS | (from ? FORMAT_MESSAGE_FROM_HMODULE : FORMAT_MESSAGE_FROM_SYSTEM),
                             from, code, 0, (wchar_t *)&t, 0, nullptr);
    wstring s = n ? trim(wstring(t, n)) : L"";
    if (t) LocalFree(t);
    return s.empty() ? L"Windows error " + std::to_wstring(code) : s;
}

struct File {
    HANDLE h;
    File(const fs::path &p, DWORD access, DWORD share, DWORD how) : h(CreateFileW(p.c_str(), access, share, nullptr, how, FILE_ATTRIBUTE_NORMAL, nullptr)) {
        if (h == INVALID_HANDLE_VALUE) { DWORD e = GetLastError(); throw Stop{windowsError(e) + L" (" + p.wstring() + L")"}; }
    }
    ~File() { CloseHandle(h); }
};
string readFile(const fs::path &p) {
    File f(p, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, OPEN_EXISTING);
    string s;
    char b[65536];
    DWORD n;
    while (ReadFile(f.h, b, sizeof b, &n, nullptr) && n) s.append(b, n);
    return s;
}
void writeFile(const fs::path &p, const string &text) {
    File f(p, GENERIC_WRITE, FILE_SHARE_READ, CREATE_ALWAYS);
    DWORD n;
    if (!WriteFile(f.h, text.data(), (DWORD)text.size(), &n, nullptr) || n != text.size()) throw Stop{windowsError(GetLastError()) + L" (" + p.wstring() + L")"};
}

struct Sha {
    BCRYPT_ALG_HANDLE a = nullptr;
    BCRYPT_HASH_HANDLE h = nullptr;
    Sha() {
        if (BCryptOpenAlgorithmProvider(&a, BCRYPT_SHA256_ALGORITHM, nullptr, 0) || BCryptCreateHash(a, &h, nullptr, 0, nullptr, 0, 0)) throw Stop{L"Windows cannot work out checksums."};
    }
    ~Sha() { if (h) BCryptDestroyHash(h); if (a) BCryptCloseAlgorithmProvider(a, 0); }
    void add(const void *p, size_t n) { BCryptHashData(h, (PUCHAR)p, (ULONG)n, 0); }
    wstring end() {
        unsigned char d[32];
        BCryptFinishHash(h, d, 32, 0);
        wstring s;
        for (unsigned char c : d) { s += L"0123456789ABCDEF"[c >> 4]; s += L"0123456789ABCDEF"[c & 15]; }
        return s;
    }
};
wstring sha256(const void *p, size_t n) { Sha s; s.add(p, n); return s.end(); }
wstring sha256(const fs::path &file) {
    File f(file, GENERIC_READ, FILE_SHARE_READ, OPEN_EXISTING);
    Sha s;
    std::vector<char> b(1 << 20);
    DWORD n;
    for (;;) {
        if (!ReadFile(f.h, b.data(), (DWORD)b.size(), &n, nullptr)) throw Stop{windowsError(GetLastError()) + L" (" + file.wstring() + L")"};
        if (!n) return s.end();
        s.add(b.data(), n);
    }
}

std::vector<fs::path> patches() {
    std::vector<fs::path> v;
    for (auto &e : fs::directory_iterator(root / L"patches")) if (same(e.path().extension().wstring(), L".patch")) v.push_back(e.path());
    std::sort(v.begin(), v.end(), [](const fs::path &a, const fs::path &b) {
        wstring x = a.filename().wstring(), y = b.filename().wstring();
        return CompareStringOrdinal(x.c_str(), -1, y.c_str(), -1, TRUE) == CSTR_LESS_THAN; });
    return v;
}
wstring commit() { return trim(wide(readFile(root / L"scripts" / L"engine.txt"))); }
wstring stamp() {
    wstring s = commit();
    for (auto &p : patches()) s += L" " + sha256(p);
    return s;
}

bool isFile(const fs::path &p) { DWORD a = GetFileAttributesW(p.c_str()); return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY); }
bool isFolder(const fs::path &p) { DWORD a = GetFileAttributesW(p.c_str()); return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY); }
static bool isLink(const fs::path &p) { DWORD a = GetFileAttributesW(p.c_str()); return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_REPARSE_POINT); }

// Does the link lead to the folder? A file made on one side must be seen on the other.
static bool leads(const fs::path &link, const fs::path &data) {
    wstring probe = L"link-" + std::to_wstring(GetCurrentProcessId()) + L".tmp";
    writeFile(data / probe, "");
    bool ok = isFile(link / probe);
    DeleteFileW((data / probe).c_str());
    return ok;
}
static bool longPaths() {
    DWORD v = 0, n = sizeof v;
    return RegGetValueW(HKEY_LOCAL_MACHINE, L"SYSTEM\\CurrentControlSet\\Control\\FileSystem", L"LongPathsEnabled", RRF_RT_REG_DWORD, nullptr, &v, &n) == 0 && v == 1;
}
wstring shortWay(const wstring &folderName) {
    wstring data = folderName;
    while (!data.empty() && data.back() == L'\\') data.pop_back();
    if (!data.empty() && data.back() == L':') return data + L"\\";
    if (data.size() <= 70) return data;
    wstring low = lower(data), id = lower(sha256(low.data(), low.size() * 2).substr(0, 8)), local;
    PWSTR known = nullptr;   // empty when the folder cannot be reached
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &known))) local = known;
    CoTaskMemFree(known);
    wstring places[] = {local.empty() ? L"" : (fs::path(local) / L"SO3Recomp").wstring(), data.substr(0, 3) + L"SO3Recomp"};
    for (auto &place : places) {
        if (data.size() > 150) break;   // the compiler finds its own folder behind the link, and its headers need 106 more
        if (place.empty() || place.size() > 61 || place.find_first_of(L";%[]'") != wstring::npos || place.starts_with(L"\\\\")) continue;
        fs::path link = fs::path(place) / id;
        try {
            fs::create_directories(data);
            fs::create_directories(place);
            if (isLink(link)) {
                if (leads(link, data)) return link.wstring();
                RemoveDirectoryW(link.c_str());   // only the link
            }
            if (isFolder(link)) continue;   // someone's own folder
            output(quote(env(L"SystemRoot") + L"\\System32\\cmd.exe") + L" /d /s /c \"mklink /J \"" + link.wstring() + L"\" \"" + data + L"\"\"", place, nullptr, [](const wstring &) {});
            if (leads(link, data)) return link.wstring();
        } catch (const Stop &) {} catch (const std::exception &) {}
    }
    if (data.size() <= 90 || longPaths()) return data;
    throw Stop{L"The game's folder is too deep for the build tools (Windows stops at 260 characters): " + data +
               L"\nPlease choose a shorter games folder in your launcher's settings, for example C:\\Games, and install the game again."};
}

// A virus scanner can hold a file just written for a moment.
void retry(const std::function<void()> &what) {
    for (int i = 0;; i++) {
        try { what(); return; }
        catch (const fs::filesystem_error &e) {
            int c = e.code().value();
            if (i >= 20 || c == ERROR_FILE_NOT_FOUND || c == ERROR_PATH_NOT_FOUND) throw;
        }
        Sleep(250);
    }
}
static void check(bool ok, const char *what, const fs::path &p) { if (!ok) throw fs::filesystem_error(what, p, std::error_code((int)GetLastError(), std::system_category())); }
void deleteFile(const fs::path &p) {
    retry([&] {
        DWORD a = GetFileAttributesW(p.c_str());
        if (a == INVALID_FILE_ATTRIBUTES) return;
        if (a & FILE_ATTRIBUTE_READONLY) SetFileAttributesW(p.c_str(), FILE_ATTRIBUTE_NORMAL);
        check(DeleteFileW(p.c_str()), "delete", p);
    });
}
void deleteTree(const fs::path &p) {
    if (!isFolder(p)) return;
    if (!isLink(p)) {
        std::vector<fs::path> in;
        for (auto &e : fs::directory_iterator(p)) in.push_back(e.path());
        for (auto &e : in) if (isFolder(e)) deleteTree(e); else deleteFile(e);
    }
    retry([&] { check(RemoveDirectoryW(p.c_str()), "delete", p); });
}
void moveTree(const fs::path &from, const fs::path &to) { retry([&] { check(MoveFileExW(from.c_str(), to.c_str(), 0), "move", from); }); }   // all of it or nothing

// The build gives the player's disc image a second name (a hard link). Taking that away must also work when the image is write-protected,
// and leave the image as it was: both names share that mark.
void deleteSecondName(const fs::path &file, const std::vector<wstring> &images) {
    DWORD was = GetFileAttributesW(file.c_str());
    if (was == INVALID_FILE_ATTRIBUTES) return;
    std::vector<wstring> marked;
    if (was & FILE_ATTRIBUTE_READONLY)
        for (auto &i : images) {
            DWORD a = i.empty() ? INVALID_FILE_ATTRIBUTES : GetFileAttributesW(i.c_str());
            if (a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_READONLY)) marked.push_back(i);
        }
    auto back = [&] { for (auto &i : marked) SetFileAttributesW(i.c_str(), GetFileAttributesW(i.c_str()) | FILE_ATTRIBUTE_READONLY); };
    if (was & FILE_ATTRIBUTE_READONLY) SetFileAttributesW(file.c_str(), was & ~FILE_ATTRIBUTE_READONLY);
    try { deleteFile(file); } catch (...) { back(); throw; }
    back();
}

std::map<string, wstring> readJson(const fs::path &file) {
    std::map<string, wstring> m;
    string s;
    try { s = readFile(file); } catch (const Stop &) { return m; }
    size_t at = 0;
    auto text = [&](wstring &out) {   // at stands on the opening quote
        string part;
        for (at++; at < s.size() && s[at] != '"'; at++) {
            if (s[at] != '\\') { part += s[at]; continue; }
            if (++at >= s.size()) return false;
            char c = s[at];
            if (c == 'u') {
                if (at + 4 >= s.size()) return false;
                out += wide(part); part.clear();
                out += (wchar_t)strtoul(s.substr(at + 1, 4).c_str(), nullptr, 16);
                at += 4;
            }
            else part += c == 'n' ? '\n' : c == 't' ? '\t' : c == 'r' ? '\r' : c == 'b' ? '\b' : c == 'f' ? '\f' : c;
        }
        out += wide(part);
        return at < s.size() && s[at++] == '"';
    };
    auto space = [&] { while (at < s.size() && isspace((unsigned char)s[at])) at++; };
    while ((at = s.find('"', at)) != string::npos) {
        wstring key, value;
        if (!text(key)) break;
        space();
        if (at >= s.size() || s[at] != ':') continue;
        at++; space();
        if (at < s.size() && s[at] == '"') { if (!text(value)) break; m[utf8(key)] = value; }
    }
    return m;
}
string jsonText(const wstring &w) {
    string r = "\"";
    for (char c : utf8(w)) {
        if (c == '"' || c == '\\') { r += '\\'; r += c; }
        else if ((unsigned char)c < 32) { char b[8]; snprintf(b, sizeof b, "\\u%04x", c); r += b; }
        else r += c;
    }
    return r + '"';
}

wstring env(const wchar_t *name) {
    DWORD n = GetEnvironmentVariableW(name, nullptr, 0);
    if (!n) return L"";
    wstring s(n, 0);
    s.resize(GetEnvironmentVariableW(name, s.data(), n));
    return s;
}
void setEnv(const wchar_t *name, const wstring *value) { SetEnvironmentVariableW(name, value ? value->c_str() : nullptr); }

wstring quote(const wstring &a) {
    wstring s = L"\"";
    size_t slashes = 0;
    for (wchar_t c : a) {
        if (c == L'\\') { slashes++; continue; }
        s.append(c == L'"' ? slashes * 2 + 1 : slashes, L'\\') += c;
        slashes = 0;
    }
    return s.append(slashes * 2, L'\\') + L'"';
}

void endWithMe() {
    static HANDLE job = nullptr;
    if (job) return;
    job = CreateJobObjectW(nullptr, nullptr);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION info = {};
    info.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    SetInformationJobObject(job, JobObjectExtendedLimitInformation, &info, sizeof info);
    AssignProcessToJobObject(job, GetCurrentProcess());
}

// Starts a program that gets these three handles of ours and no other.
static HANDLE start(const wstring &line, const fs::path &dir, wchar_t *block, HANDLE in, HANDLE out, HANDLE err) {
    HANDLE give[3] = {in, out, err};
    for (HANDLE h : give) SetHandleInformation(h, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT);
    SIZE_T n = 0;
    InitializeProcThreadAttributeList(nullptr, 1, 0, &n);
    std::vector<char> room(n);
    STARTUPINFOEXW si = {};
    si.StartupInfo.cb = sizeof si;
    si.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
    si.StartupInfo.hStdInput = in; si.StartupInfo.hStdOutput = out; si.StartupInfo.hStdError = err;
    si.lpAttributeList = (LPPROC_THREAD_ATTRIBUTE_LIST)room.data();
    InitializeProcThreadAttributeList(si.lpAttributeList, 1, 0, &n);
    UpdateProcThreadAttribute(si.lpAttributeList, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, give, out == err ? 2 * sizeof(HANDLE) : sizeof give, nullptr, nullptr);
    PROCESS_INFORMATION pi = {};
    wstring copy = line;
    BOOL ok = CreateProcessW(nullptr, copy.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW | CREATE_UNICODE_ENVIRONMENT | EXTENDED_STARTUPINFO_PRESENT, block, dir.c_str(), &si.StartupInfo, &pi);
    DWORD e = GetLastError();
    DeleteProcThreadAttributeList(si.lpAttributeList);
    if (!ok) throw Stop{windowsError(e)};
    CloseHandle(pi.hThread);
    return pi.hProcess;
}

Child::Child(const fs::path &exe, const std::vector<wstring> &args, const fs::path &dir, const fs::path &out, const fs::path &err) {
    wstring line = quote(exe.wstring());
    for (auto &a : args) line += L" " + quote(a);
    const DWORD all = FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE;
    File in(L"NUL", GENERIC_READ, all, OPEN_EXISTING), o(out, GENERIC_WRITE, all, CREATE_ALWAYS), e(err, GENERIC_WRITE, all, CREATE_ALWAYS);
    process = start(line, dir, nullptr, in.h, o.h, e.h);
}

int output(const wstring &line, const fs::path &dir, const std::vector<std::pair<wstring, wstring>> *environment, const Say &each) {
    wstring block;
    if (environment) {
        auto sorted = *environment;
        std::sort(sorted.begin(), sorted.end(), [](auto &a, auto &b) { return CompareStringOrdinal(a.first.c_str(), -1, b.first.c_str(), -1, TRUE) == CSTR_LESS_THAN; });
        for (auto &v : sorted) (block += v.first + L"=" + v.second) += L'\0';
        block += L'\0';
    }
    HANDLE r, w;
    if (!CreatePipe(&r, &w, nullptr, 0)) throw Stop{windowsError(GetLastError())};
    HANDLE process;
    try {
        File in(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, OPEN_EXISTING);
        process = start(line, dir, environment ? block.data() : nullptr, in.h, w, w);
    } catch (...) { CloseHandle(r); CloseHandle(w); throw; }
    CloseHandle(w);
    string part;
    char b[4096];
    DWORD n;
    bool bad = false;   // an error in each (a full drive): the program still gets its output read to the end, or it would hang
    Stop why;
    auto hand = [&](string s) {
        if (!s.empty() && s.back() == '\r') s.pop_back();
        if (bad) return;
        try { each(wide(s)); } catch (const Stop &e) { bad = true; why = e; }
    };
    while (ReadFile(r, b, sizeof b, &n, nullptr) && n) {
        part.append(b, n);
        size_t from = 0, to;
        while ((to = part.find('\n', from)) != string::npos) { hand(part.substr(from, to - from)); from = to + 1; }
        part.erase(0, from);
    }
    if (!part.empty()) hand(part);
    CloseHandle(r);
    WaitForSingleObject(process, INFINITE);
    DWORD code = 1;
    GetExitCodeProcess(process, &code);
    CloseHandle(process);
    if (bad) throw why;
    return (int)code;
}
