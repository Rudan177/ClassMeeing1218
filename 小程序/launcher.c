/*
 * 立德启新程 六星耀朝阳 · 一键打开本地班会（Win32 原生小程序）
 *
 * 行为：只用系统默认浏览器打开【本地】的 index.html，不联网、不走 GitHub Pages。
 *   1. exe 所在目录有 index.html → 打开它；
 *   2. exe 上一级目录有 index.html（小程序放在班会文件夹的子目录里）→ 打开它；
 *   3. 都找不到 → 弹窗提示把小程序放回班会文件夹（与 index.html 同目录，或放在其任意子目录）。
 *
 * 编译：zig cc -target x86_64-windows-gnu -municode -O2 -s -Wl,--subsystem,windows launcher.c -o 一键打开班会.exe -lshell32 -lshlwapi
 */
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <shlwapi.h>

static int open_local(HWND hwnd, const wchar_t *html_path)
{
    /* 文件地址：file:///C:/... 并把非 ASCII / 空格做 URL 转义 */
    wchar_t fileurl[MAX_PATH * 4];
    wsprintfW(fileurl, L"file:///%s", html_path);
    for (wchar_t *p = fileurl; *p; ++p) if (*p == L'\\') *p = L'/';

    wchar_t escaped[MAX_PATH * 6];
    DWORD elen = (DWORD)(sizeof(escaped) / sizeof(escaped[0]));
    if (UrlCanonicalizeW(fileurl, escaped, &elen, 0) == S_OK) {
        HINSTANCE r = ShellExecuteW(hwnd, L"open", escaped, NULL, NULL, SW_SHOWNORMAL);
        if ((INT_PTR)r > 32) return 0;
    }
    HINSTANCE r2 = ShellExecuteW(hwnd, L"open", fileurl, NULL, NULL, SW_SHOWNORMAL);
    return ((INT_PTR)r2 > 32) ? 0 : 1;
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

    /* 1) 同目录 index.html */
    wsprintfW(local, L"%s\\index.html", exe);
    if (PathFileExistsW(local)) found = 1;

    /* 2) 上一级目录 index.html */
    if (!found) {
        wchar_t parent[MAX_PATH];
        lstrcpynW(parent, exe, MAX_PATH);
        PathRemoveFileSpecW(parent);
        wsprintfW(local, L"%s\\index.html", parent);
        if (PathFileExistsW(local)) found = 1;
    }

    if (!found) {
        MessageBoxW(NULL,
            L"没有找到本地的 index.html。\n\n"
            L"请把「一键打开班会.exe」放回班会文件夹里：\n"
            L"· 与 index.html 放在同一目录，或\n"
            L"· 放在班会文件夹的任意子目录里（例如原来的「小程序」文件夹）。\n\n"
            L"本程序只打开本地页面，不会打开网页。",
            L"一键打开班会", MB_ICONINFORMATION);
        return 0;
    }

    if (open_local(NULL, local) == 0) return 0;

    MessageBoxW(NULL,
        L"没能调用浏览器打开本地页面。\n请直接双击同一目录下的 index.html。",
        L"一键打开班会", MB_ICONWARNING);
    return 1;
}
