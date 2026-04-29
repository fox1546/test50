#include "framework.h"
#include "mfc_demo.h"
#include "GameLogic.h"
#include <commctrl.h>

#pragma comment(lib, "comctl32.lib")

#define MAX_LOADSTRING 100

HINSTANCE hInst;
WCHAR szTitle[MAX_LOADSTRING];
WCHAR szWindowClass[MAX_LOADSTRING];

GameLogic g_gameLogic;

ATOM                MyRegisterClass(HINSTANCE hInstance);
BOOL                InitInstance(HINSTANCE, int);
LRESULT CALLBACK    WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    About(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    ConfigDialogProc(HWND, UINT, WPARAM, LPARAM);

struct ColorOption
{
    COLORREF color;
    wchar_t name[32];
};

ColorOption g_colorOptions[] = {
    { RGB(0, 128, 0), L"Green" },
    { RGB(139, 69, 19), L"Brown" },
    { RGB(70, 130, 180), L"Blue" },
    { RGB(210, 180, 140), L"Beige" },
    { RGB(255, 255, 255), L"White" },
    { RGB(220, 220, 220), L"Gray" }
};

int g_colorOptionCount = sizeof(g_colorOptions) / sizeof(ColorOption);

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
                     _In_opt_ HINSTANCE hPrevInstance,
                     _In_ LPWSTR    lpCmdLine,
                     _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    INITCOMMONCONTROLSEX icex;
    icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
    icex.dwICC = ICC_STANDARD_CLASSES | ICC_UPDOWN_CLASS;
    InitCommonControlsEx(&icex);

    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    LoadStringW(hInstance, IDC_MFCDEMO, szWindowClass, MAX_LOADSTRING);
    MyRegisterClass(hInstance);

    if (!InitInstance(hInstance, nCmdShow))
    {
        return FALSE;
    }

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_MFCDEMO));

    MSG msg;

    while (GetMessage(&msg, nullptr, 0, 0))
    {
        if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    return (int)msg.wParam;
}

ATOM MyRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex;

    wcex.cbSize = sizeof(WNDCLASSEX);

    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = WndProc;
    wcex.cbClsExtra = 0;
    wcex.cbWndExtra = 0;
    wcex.hInstance = hInstance;
    wcex.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_MFCDEMO));
    wcex.hCursor = LoadCursor(nullptr, IDC_HAND);
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wcex.lpszMenuName = MAKEINTRESOURCEW(IDC_MFCDEMO);
    wcex.lpszClassName = szWindowClass;
    wcex.hIconSm = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

    return RegisterClassExW(&wcex);
}

BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
    hInst = hInstance;

    HWND hWnd = CreateWindowW(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, 0, 800, 600, nullptr, nullptr, hInstance, nullptr);

    if (!hWnd)
    {
        return FALSE;
    }

    g_gameLogic.SetHWnd(hWnd);
    g_gameLogic.InitGame();

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    return TRUE;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE:
    {
        g_gameLogic.SetHWnd(hWnd);
        g_gameLogic.InitGame();
        break;
    }

    case WM_COMMAND:
    {
        int wmId = LOWORD(wParam);
        switch (wmId)
        {
        case IDM_GAME_CONFIG:
            if (!g_gameLogic.IsGameRunning())
            {
                DialogBox(hInst, MAKEINTRESOURCE(IDD_CONFIG_DIALOG), hWnd, ConfigDialogProc);
            }
            else
            {
                MessageBox(hWnd, L"Game is running. Cannot change settings!", L"Warning", MB_OK | MB_ICONWARNING);
            }
            break;

        case IDM_GAME_START:
            if (!g_gameLogic.IsGameRunning() && !g_gameLogic.IsGameOver())
            {
                g_gameLogic.StartGame();
            }
            else if (g_gameLogic.IsGameOver())
            {
                int result = MessageBox(hWnd, L"Game Over. Start new game?", L"Confirm", MB_YESNO | MB_ICONQUESTION);
                if (result == IDYES)
                {
                    g_gameLogic.ResetGame();
                    g_gameLogic.StartGame();
                }
            }
            else
            {
                MessageBox(hWnd, L"Game is already running!", L"Info", MB_OK | MB_ICONINFORMATION);
            }
            break;

        case IDM_ABOUT:
            DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
            break;

        case IDM_EXIT:
            if (g_gameLogic.IsGameRunning())
            {
                int result = MessageBox(hWnd, L"Game is running. Really quit?", L"Confirm Exit", MB_YESNO | MB_ICONQUESTION);
                if (result == IDNO)
                {
                    return 0;
                }
                g_gameLogic.StopGame();
            }
            DestroyWindow(hWnd);
            break;

        default:
            return DefWindowProc(hWnd, message, wParam, lParam);
        }
        break;
    }

    case WM_LBUTTONDOWN:
    {
        int x = LOWORD(lParam);
        int y = HIWORD(lParam);
        g_gameLogic.OnMouseClick(x, y);
        break;
    }

    case WM_TIMER:
    {
        if (wParam == WM_GAME_TIMER)
        {
            g_gameLogic.OnGameTimer();
        }
        else if (wParam >= 1000)
        {
            g_gameLogic.OnMoleTimer((int)wParam - 1000);
        }
        break;
    }

    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);
        g_gameLogic.OnPaint(hdc);
        EndPaint(hWnd, &ps);
        break;
    }

    case WM_ERASEBKGND:
    {
        return 1;
    }

    case WM_SIZE:
    {
        g_gameLogic.InitGame();
        InvalidateRect(hWnd, NULL, TRUE);
        break;
    }

    case WM_DESTROY:
    {
        g_gameLogic.StopGame();
        PostQuitMessage(0);
        break;
    }

    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
}

INT_PTR CALLBACK ConfigDialogProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_INITDIALOG:
    {
        GameConfig config = g_gameLogic.GetConfig();

        HWND hCombo = GetDlgItem(hDlg, IDC_COMBO_COLOR);
        for (int i = 0; i < g_colorOptionCount; i++)
        {
            SendMessage(hCombo, CB_ADDSTRING, 0, (LPARAM)g_colorOptions[i].name);
            if (wcscmp(config.bgColorName, g_colorOptions[i].name) == 0)
            {
                SendMessage(hCombo, CB_SETCURSEL, i, 0);
            }
        }

        SetDlgItemInt(hDlg, IDC_EDIT_HOLES, config.holeCount, FALSE);
        SetDlgItemInt(hDlg, IDC_EDIT_MOLECOUNT, config.totalMoles, FALSE);
        SetDlgItemInt(hDlg, IDC_EDIT_FREQUENCY, config.frequencySeconds, FALSE);

        HWND hSpinHoles = GetDlgItem(hDlg, IDC_SPIN_HOLES);
        SendMessage(hSpinHoles, UDM_SETRANGE, 0, MAKELPARAM(20, 1));
        SendMessage(hSpinHoles, UDM_SETPOS, 0, config.holeCount);

        HWND hSpinMoles = GetDlgItem(hDlg, IDC_SPIN_MOLECOUNT);
        SendMessage(hSpinMoles, UDM_SETRANGE, 0, MAKELPARAM(100, 5));
        SendMessage(hSpinMoles, UDM_SETPOS, 0, config.totalMoles);

        HWND hSpinFreq = GetDlgItem(hDlg, IDC_SPIN_FREQUENCY);
        SendMessage(hSpinFreq, UDM_SETRANGE, 0, MAKELPARAM(10, 1));
        SendMessage(hSpinFreq, UDM_SETPOS, 0, config.frequencySeconds);

        return (INT_PTR)TRUE;
    }

    case WM_COMMAND:
    {
        if (LOWORD(wParam) == IDOK)
        {
            GameConfig config = g_gameLogic.GetConfig();

            HWND hCombo = GetDlgItem(hDlg, IDC_COMBO_COLOR);
            int colorIndex = (int)SendMessage(hCombo, CB_GETCURSEL, 0, 0);
            if (colorIndex >= 0 && colorIndex < g_colorOptionCount)
            {
                config.bgColor = g_colorOptions[colorIndex].color;
                wcscpy_s(config.bgColorName, g_colorOptions[colorIndex].name);
            }

            BOOL translated;
            int holes = GetDlgItemInt(hDlg, IDC_EDIT_HOLES, &translated, FALSE);
            if (translated && holes >= 1 && holes <= 20)
            {
                config.holeCount = holes;
            }

            int moles = GetDlgItemInt(hDlg, IDC_EDIT_MOLECOUNT, &translated, FALSE);
            if (translated && moles >= 5 && moles <= 100)
            {
                config.totalMoles = moles;
            }

            int freq = GetDlgItemInt(hDlg, IDC_EDIT_FREQUENCY, &translated, FALSE);
            if (translated && freq >= 1 && freq <= 10)
            {
                config.frequencySeconds = freq;
            }

            g_gameLogic.SetConfig(config);
            g_gameLogic.InitGame();

            EndDialog(hDlg, IDOK);
            return (INT_PTR)TRUE;
        }
        else if (LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, IDCANCEL);
            return (INT_PTR)TRUE;
        }
        break;
    }
    }
    return (INT_PTR)FALSE;
}
