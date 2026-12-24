// StarOcean3.exe: runs StarOcean3.cmd next to it without a console window and passes its exit code on.
#include <windows.h>
#include <wchar.h>
int WINAPI wWinMain(HINSTANCE h, HINSTANCE p, PWSTR args, int show) {
    static wchar_t dir[32768], cmd[65536];
    GetModuleFileNameW(NULL, dir, 32768);
    wchar_t *slash = wcsrchr(dir, L'\\');
    if (slash) *slash = 0;
    _snwprintf(cmd, 65535, L"powershell.exe -NoProfile -ExecutionPolicy Bypass -File \"%ls\\scripts\\launch.ps1\" %ls", dir, args);
    STARTUPINFOW si = {sizeof si};
    PROCESS_INFORMATION pi;
    if (!CreateProcessW(NULL, cmd, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, dir, &si, &pi)) return 1;
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 1;
    GetExitCodeProcess(pi.hProcess, &code);
    if (code == 120) MessageBoxW(NULL, L"The game is not built yet.\nRun StarOcean3.cmd --prepare with your two disc images (see README.md).", L"Star Ocean 3 Recomp", MB_ICONINFORMATION);
    if (code == 121) MessageBoxW(NULL, L"A disc image is not where it was during setup.\nPut it back or run setup again.", L"Star Ocean 3 Recomp", MB_ICONINFORMATION);
    return (int)code;
}
