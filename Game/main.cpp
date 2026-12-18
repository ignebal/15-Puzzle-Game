#include <windows.h>
#include "resource.h"

const char CLASS_NAME[] = "GameWindow";

typedef void (*PFN_RESET)(int*, int);
typedef int (*PFN_MOVE)(int*, int, int);
typedef int (*PFN_SOLVED)(const int*, int);
typedef void (*PFN_SHUFFLE)(int*, int, unsigned int);

HMODULE g_hDLL = NULL;
PFN_RESET pReset = NULL;
PFN_MOVE pMove = NULL;
PFN_SOLVED pSolved = NULL;
PFN_SHUFFLE pShuffle = NULL;

int g_board[16];
const int N = 4;
const int TILE = 100;

INT_PTR CALLBACK AboutDlgProc(HWND dlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
        case WM_INITDIALOG:
            return TRUE;
        case WM_COMMAND:
            if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
            {
                EndDialog(dlg, IDOK);
                return TRUE;
            }
            break;
    }
    return FALSE;
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;

        case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);

            HFONT font = CreateFontA(-48, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                                     CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

            HFONT oldFont = (HFONT)SelectObject(hdc, font);
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, RGB(255, 255, 255));

            for (int i = 0; i < N * N; i++)
            {
                if (g_board[i] == 0) continue;

                int x = (i % N) * TILE;
                int y = (i / N) * TILE;
                RECT r = {x + 2, y + 2, x + TILE - 2, y + TILE - 2};

                HBRUSH brush = CreateSolidBrush(RGB(134, 93, 156));
                FillRect(hdc, &r, brush);
                DeleteObject(brush);

                char text[8];
                wsprintf(text, "%d", g_board[i]);
                DrawTextA(hdc, text, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            }

            SelectObject(hdc, oldFont);
            DeleteObject(font);
            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_LBUTTONDOWN:
        {
            int x = LOWORD(lParam);
            int y = HIWORD(lParam);

            if (x < N * TILE && y < N * TILE)
            {
                int pos = (y / TILE) * N + (x / TILE);

                if (pMove(g_board, N, pos))
                {
                    InvalidateRect(hwnd, NULL, TRUE);
                    UpdateWindow(hwnd);

                    if (pSolved(g_board, N))
                        MessageBoxA(hwnd, "Solved!", "15 Puzzle", MB_OK | MB_ICONERROR);
                }
            }
            return 0;
        }
        case WM_COMMAND:
            switch (LOWORD(wParam))
            {
                case IDM_NEW:
                    pShuffle(g_board, N, GetTickCount());
                    InvalidateRect(hwnd, NULL, TRUE);
                    break;
                case IDM_EXIT:
                    DestroyWindow(hwnd);
                    break;
                case IDM_ABOUT:
                    DialogBoxA(GetModuleHandle(NULL), MAKEINTRESOURCEA(IDD_ABOUT), hwnd, AboutDlgProc);
                    break;
            }
            return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR cmdLine, int nShow)
{
    g_hDLL = LoadLibraryA("GameDLL.dll");
    if (!g_hDLL)
    {
        MessageBoxA(NULL, "Could not load the DLL.", "Error", MB_OK | MB_ICONERROR);
        return 1;
    }

    pReset = (PFN_RESET)GetProcAddress(g_hDLL, "PuzzleReset");
    pMove = (PFN_MOVE)GetProcAddress(g_hDLL, "PuzzleMove");
    pSolved = (PFN_SOLVED)GetProcAddress(g_hDLL, "PuzzleIsSolved");
    pShuffle = (PFN_SHUFFLE)GetProcAddress(g_hDLL, "PuzzleShuffle");

    if (!pReset)
    {
        MessageBoxA(NULL, "PuzzleReset not found.", "Error", MB_OK | MB_ICONERROR);
        return 1;
    }

    if (!pMove || !pSolved || !pShuffle)
    {
        MessageBoxA(NULL, "Functions not found in the DLL.", "Error", MB_OK | MB_ICONERROR);
        return 1;
    }

    pShuffle(g_board, N, GetTickCount());

    WNDCLASS wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorA(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = CLASS_NAME;
    wc.lpszMenuName = MAKEINTRESOURCEA(IDM_MAIN);
    wc.hIcon = LoadIconA(hInst, MAKEINTRESOURCEA(IDI_APP));
    RegisterClassA(&wc);

    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;

    RECT r = {0, 0, N * TILE, N * TILE};
    AdjustWindowRect(&r, style, TRUE);

    HWND hwnd = CreateWindowA(CLASS_NAME, "15 Puzzle", style, CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, NULL, NULL, hInst, NULL);

    ShowWindow(hwnd, nShow);
    UpdateWindow(hwnd);


    MSG msg;
    while (GetMessageA(&msg, NULL, 0, 0) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    FreeLibrary(g_hDLL);
    return (int)msg.wParam;
}
