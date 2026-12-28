#define _WIN32_WINNT 0x0a00
#include <windows.h>
#include <commctrl.h>
#include <uxtheme.h>
#include <stdio.h>
int main(void) {
    InitCommonControls();
    printf("themed %d\n",IsAppThemed());
    WNDCLASSW wc = {.lpszClassName=L"MetricProbe",.hInstance=GetModuleHandleW(NULL),.lpfnWndProc=DefWindowProcW};
    RegisterClassW(&wc);
    for (int ctx = 1; ctx <= 4; ++ctx) {
        SetThreadDpiAwarenessContext((HANDLE)(intptr_t)-ctx);
        HMENU bar = CreateMenu();
        AppendMenuW(bar,MF_POPUP,(UINT_PTR)CreatePopupMenu(),L"File");
        AppendMenuW(bar,MF_STRING,1,L"Edit");
        DWORD style = WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN;
        HWND h = CreateWindowExW(WS_EX_WINDOWEDGE,wc.lpszClassName,L"Metric",style,0,0,800,600,NULL,bar,wc.hInstance,NULL);
        char buf[MAX_PATH];
        GetModuleFileNameA(GetModuleHandleA("comctl32.dll"),buf,sizeof buf);
        printf("themed %d active %d %s\n",IsAppThemed(),IsThemeActive(),buf);
        SetWindowPos(h,NULL,-16000,-16000,800,600,SWP_FRAMECHANGED|SWP_NOACTIVATE|SWP_NOZORDER|SWP_SHOWWINDOW);
        DrawMenuBar(h);
        UpdateWindow(h);
        RECT c, wr, adj = {0}, nomenu = {0};
        GetWindowRect(h,&wr); GetClientRect(h,&c);
        UINT dpi = GetDpiForWindow(h);
        AdjustWindowRectExForDpi(&adj,style,TRUE,WS_EX_WINDOWEDGE,dpi);
        AdjustWindowRectExForDpi(&nomenu,style,FALSE,WS_EX_WINDOWEDGE,dpi);
        MENUBARINFO info = {sizeof(info)};
        GetMenuBarInfo(h,OBJID_MENU,0,&info);
        printf("ctx %d dpi %u metric %d bar %ld actual %ld adj %ld diff %ld\n",ctx,dpi,GetSystemMetricsForDpi(SM_CYMENU,dpi),info.rcBar.bottom-info.rcBar.top,wr.bottom-wr.top-c.bottom-nomenu.bottom+nomenu.top,adj.bottom-adj.top-nomenu.bottom+nomenu.top,wr.bottom-wr.top-c.bottom-adj.bottom+adj.top);
        DestroyWindow(h);
    }
}
