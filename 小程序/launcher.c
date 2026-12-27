/*
 * 立德启新程 六星耀朝阳 · 一键打开班会（Win32 原生小程序，无 Electron / 无运行时依赖）
 *
 * 行为：
 *   1. 若 exe 所在目录或上一级目录存在 index.html，用默认浏览器打开本地页面（离线也能放映）；
 *   2. 否则用默认浏览器打开 GitHub Pages HTTPS 地址（https://rudan177.github.io/ClassMeeing1218/）。
 * 编译：zig cc -target x86_64-windows-gnu -mwindows -O2 -s launcher.c -o 一键打开班会.exe -lshell32 -lshlwapi
 */
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <shlwapi.h>

static const wchar_t *HTTPS_URL = L"https://rudan177.github.io/ClassMeeing1218/";

static int open_target(HWND hwnd, const wchar_t *target)
{
    HINSTANCE r = ShellExecuteW(hwnd, L"open", target, NULL, NULL, SW_SHOWNORMAL);
    return ((INT_PTR)r > 32) ? 0 : 1;
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE hPrev, PWSTR cmd, int show)
{
    (void)hInst; (void)hPrev; (void)cmd; (void)show;

    wchar_t exe[MAX_PATH];
    DWORD n = GetModuleFileNameW(NULL, exe, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) {
        MessageBoxW(NULL, L"无法获取程序所在目录。", L"一键打开班会", MB_ICONERROR);
        return 1;
    }
    PathRemoveFileSpecW(exe);                      /* exe 所在目录 */

    wchar_t local[MAX_PATH * 2];
    int found = 0;

    /* 同目录 index.html */
    wsprintfW(local, L"%s\\index.html", exe);
    if (PathFileExistsW(local)) found = 1;

    /* 上一级目录 index.html（小程序放在仓库子目录时） */
    if (!found) {
        wchar_t parent[MAX_PATH];
        lstrcpynW(parent, exe, MAX_PATH);
        PathRemoveFileSpecW(parent);
        wsprintfW(local, L"%s\\index.html", parent);
        if (PathFileExistsW(local)) found = 1;
    }

    if (found) {
        wchar_t fileurl[MAX_PATH * 3];
        wsprintfW(fileurl, L"file:///%s", local);
        /* 把反斜杠统一成斜杠，并把空格等转成 %20 交给 ShellExecute */
        for (wchar_t *p = fileurl; *p; ++p) if (*p == L'\\') *p = L'/';
        wchar_t escaped[MAX_PATH * 4];
        DWORD elen = (DWORD)(sizeof(escaped) / sizeof(escaped[0]));
        if (UrlCanonicalizeW(fileurl, escaped, &elen, 0) == S_OK) {
            if (open_target(NULL, escaped) == 0) return 0;
        }
        if (open_target(NULL, fileurl) == 0) return 0;
    }

    if (open_target(NULL, HTTPS_URL) == 0) return 0;

    MessageBoxW(NULL,
        L"没能打开浏览器。\n请手动访问：https://rudan177.github.io/ClassMeeing1218/",
        L"一键打开班会", MB_ICONWARNING);
    return 1;
}
