// StarOcean3.exe: runs StarOcean3.cmd next to it without a console window and passes its exit code on.
#include <windows.h>
#include <wchar.h>
int WINAPI wWinMain(HINSTANCE h, HINSTANCE p, PWSTR args, int show) {
    static wchar_t dir[32768], cmd[65536];
    GetModuleFileNameW(NULL, dir, 32768);
    wchar_t *slash = wcsrchr(dir, L'\\');
    if (slash) *slash = 0;
    _snwprintf(cmd, 65535, L"powershell.exe -NoProfile -ExecutionPolicy Bypass -File \"%ls\\scripts\\launch.ps1\" %ls", dir, args);
    SetEnvironmentVariableW(L"PSModulePath", NULL);  // see StarOcean3.cmd
    STARTUPINFOW si = {sizeof si};
    PROCESS_INFORMATION pi;
    if (!CreateProcessW(NULL, cmd, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, dir, &si, &pi)) {
        MessageBoxW(NULL, L"Windows PowerShell could not be started.", L"Star Ocean 3 Recomp", MB_ICONERROR);
        return 1;
    }
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 1;
    GetExitCodeProcess(pi.hProcess, &code);
    if (code == 120) MessageBoxW(NULL, L"The game is not built yet.\nRun StarOcean3.cmd --prepare with your two disc images (see README.md).", L"Star Ocean 3 Recomp", MB_ICONINFORMATION);
    if (code == 121) MessageBoxW(NULL, L"A disc image is not where it was during setup.\nPut it back or run setup again.", L"Star Ocean 3 Recomp", MB_ICONINFORMATION);
    if (code == 122) MessageBoxW(NULL, L"This package was updated. Run setup again with your two disc images; saves are kept.", L"Star Ocean 3 Recomp", MB_ICONINFORMATION);
    if (code == 1 || code == 123) MessageBoxW(NULL, L"The game could not be started. See data\\logs.", L"Star Ocean 3 Recomp", MB_ICONERROR);
    return (int)code;
}
