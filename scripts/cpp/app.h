// StarOcean3-App.exe: the setup and start of scripts\src once more, in C++. Same steps, files, messages and exit codes: either one goes on
// with what the other built. See scripts\src\Program.cs for the arguments and exit codes, build.cmd for how it is made.
#pragma once
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <filesystem>
#include <functional>
#include <map>
#include <string>
#include <utility>
#include <vector>
namespace fs = std::filesystem;
using std::string;
using std::wstring;
using Say = std::function<void(const wstring &)>;

struct Stop {   // what stops a step and is told to the player as it is
    wstring text;
    int code = 1;
};

struct Options {
    bool prepare = false;
    wstring disc1, disc2, data;
    std::vector<wstring> extra;
    static Options read(const std::vector<wstring> &args);
};

// common.cpp
extern fs::path root;   // the folder of StarOcean3-App.exe
wstring wide(const string &utf8);
string utf8(const wstring &s);
wstring lower(const wstring &s);
bool same(const wstring &a, const wstring &b);   // without regard to case
wstring trim(const wstring &s);
wstring windowsError(DWORD code);
string readFile(const fs::path &p);
void writeFile(const fs::path &p, const string &text);
wstring sha256(const void *p, size_t n);   // upper case
wstring sha256(const fs::path &file);
std::vector<fs::path> patches();
wstring commit();
wstring stamp();                            // engine commit and patch hashes: what a build was made from
wstring shortWay(const wstring &data);      // see Paths.Short in scripts\src\Paths.cs
bool isFile(const fs::path &p);
bool isFolder(const fs::path &p);
void retry(const std::function<void()> &what);
void deleteFile(const fs::path &p);
void deleteTree(const fs::path &p);         // links in it are taken away, never followed
void moveTree(const fs::path &from, const fs::path &to);
void deleteSecondName(const fs::path &file, const std::vector<wstring> &images);
std::map<string, wstring> readJson(const fs::path &file);   // the text values of a flat object
string jsonText(const wstring &s);
wstring env(const wchar_t *name);
void setEnv(const wchar_t *name, const wstring *value);
wstring quote(const wstring &a);            // one argument as Windows programs take it apart again
void endWithMe();                           // from here on, all programs this one starts end with it

struct Child {   // a program without a window whose output goes straight into two files
    HANDLE process = nullptr;
    Child(const fs::path &exe, const std::vector<wstring> &args, const fs::path &dir, const fs::path &out, const fs::path &err);
    ~Child() { if (process) CloseHandle(process); }
    Child(const Child &) = delete;
    bool wait(DWORD ms) { return WaitForSingleObject(process, ms) == WAIT_OBJECT_0; }
    int code() { DWORD c = 1; GetExitCodeProcess(process, &c); return (int)c; }
    void kill() { TerminateProcess(process, 1); wait(10000); }
};
// Runs a program and hands on each line it writes. environment: null for this program's own.
int output(const wstring &line, const fs::path &dir, const std::vector<std::pair<wstring, wstring>> *environment, const Say &each);

// tools.cpp
void download(const wstring &url, const fs::path &file, long long size, const std::function<void(long long)> &at, const Say &say);
void unpack(const fs::path &zip, const fs::path &into, int strip);
void installTools(const fs::path &dir, const fs::path &byHand, const Say &say, const std::function<void(double, const wstring &)> &step);

// setup.cpp
int discNumber(const wstring &path);        // 1 or 2 for a USA disc of the game, 0 for anything else
void setup(const Options &o, const Say &line);

// main.cpp
int play(Options o);

// window.cpp
int window(const Options &o, int why);
void tell(HWND owner, const wstring &text);
