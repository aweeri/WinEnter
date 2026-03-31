/**
 * winenter - A lightweight Windows utility to launch Command Prompt with Win+Enter
 *
 * A lightweight Windows utility that registers a system-wide low-level keyboard hook
 * to launch the Command Prompt (cmd.exe) in the user's profile directory using Win+Enter.
 * It runs quietly in the system tray and prevents the OS from triggering default actions.
 */

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include "resource.h"

// Auto-link required libraries for MSVC users
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "shell32.lib")

// Custom message identifiers
#define WM_TRAYICON (WM_USER + 1)
#define ID_TRAY_EXIT 1001

NOTIFYICONDATA nid;
HHOOK hKeyboardHook;

// Low-Level Keyboard Hook Procedure
LRESULT CALLBACK LowLevelKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode == HC_ACTION && (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN)) {
        KBDLLHOOKSTRUCT *pKeyBoard = (KBDLLHOOKSTRUCT *)lParam;
        
        if (pKeyBoard->vkCode == VK_RETURN) {
            // Check if either the Left or Right Windows key is held down
            if ((GetAsyncKeyState(VK_LWIN) & 0x8000) || (GetAsyncKeyState(VK_RWIN) & 0x8000)) {
                char userProfile[MAX_PATH];
                
                // Fallback to default directory if USERPROFILE is not found
                if (GetEnvironmentVariable("USERPROFILE", userProfile, MAX_PATH)) {
                    ShellExecute(NULL, "open", "cmd.exe", NULL, userProfile, SW_SHOWNORMAL);
                } else {
                    ShellExecute(NULL, "open", "cmd.exe", NULL, NULL, SW_SHOWNORMAL);
                }
                
                return 1; // Block the keypress from reaching other applications (e.g., Narrator)
            }
        }
    }
    return CallNextHookEx(hKeyboardHook, nCode, wParam, lParam);
}

// The main window procedure that handles messages
LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
        case WM_CREATE:
            // 1. Install Low-Level Keyboard Hook to bypass OS restrictions
            hKeyboardHook = SetWindowsHookEx(WH_KEYBOARD_LL, LowLevelKeyboardProc, GetModuleHandle(NULL), 0);
            if (hKeyboardHook == NULL) {
                MessageBox(hwnd, "Failed to install keyboard hook.", "Hook Error", MB_ICONERROR);
            }

            // 2. Configure and add the system tray icon
            nid.cbSize = sizeof(NOTIFYICONDATA);
            nid.hWnd = hwnd;
            nid.uID = 1;
            nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
            nid.uCallbackMessage = WM_TRAYICON;
            nid.hIcon = LoadIcon(GetModuleHandle(NULL), MAKEINTRESOURCE(IDI_APP_ICON)); // Custom icon
            lstrcpy(nid.szTip, "Press Win+Enter to launch CMD");
            Shell_NotifyIcon(NIM_ADD, &nid);
            break;

        case WM_TRAYICON:
            // 4. Handle right-clicks on the system tray icon
            if (lParam == WM_RBUTTONUP) {
                POINT pt;
                GetCursorPos(&pt);
                HMENU hMenu = CreatePopupMenu();
                AppendMenu(hMenu, MF_STRING, ID_TRAY_EXIT, "Exit");
                
                SetForegroundWindow(hwnd); // Required to make the menu close properly
                int cmd = TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_NONOTIFY, pt.x, pt.y, 0, hwnd, NULL);
                DestroyMenu(hMenu);
                
                if (cmd == ID_TRAY_EXIT) {
                    PostMessage(hwnd, WM_CLOSE, 0, 0);
                }
            }
            break;

        case WM_DESTROY:
            // 5. Clean up before exiting
            if (hKeyboardHook) {
                UnhookWindowsHookEx(hKeyboardHook);
            }
            Shell_NotifyIcon(NIM_DELETE, &nid);
            PostQuitMessage(0);
            break;

        default:
            return DefWindowProc(hwnd, uMsg, wParam, lParam);
    }
    return 0;
}

// WinMain prevents a standard console window from appearing
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    const char CLASS_NAME[] = "CmdLauncherClass";

    WNDCLASSEX wc = {0};
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;

    RegisterClassEx(&wc);

    // Create a hidden message-handling window
    HWND hwnd = CreateWindowEx(
        0,
        CLASS_NAME,
        "winenter",
        0, // Passing 0 instead of WS_OVERLAPPEDWINDOW keeps it hidden
        CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
        NULL, NULL, hInstance, NULL
    );

    if (hwnd == NULL) {
        return 0;
    }

    // Standard message loop
    MSG msg = {0};
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return 0;
}