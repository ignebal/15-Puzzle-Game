#include <windows.h>
#include <cstdio>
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
HBITMAP g_bmp = NULL;
int g_moves = 0;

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

void UpdateTitle(HWND hwnd)
{
    char t[64];
    wsprintfA(t, "15 Puzzle - moves: %d", g_moves);
    SetWindowTextA(hwnd, t);
}

void BuildPath(char* out, int size, const char* file)
{
    GetModuleFileNameA(NULL, out, size);
    char* slash = strrchr(out, '\\');
    if (slash) *(slash + 1) = '\0';
    strcat(out, file);
}

struct SaveData
{
    int board[N * N];
    int moves;
};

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

            HDC src = CreateCompatibleDC(hdc);
            HBITMAP oldBmp = (HBITMAP)SelectObject(src, g_bmp);

            HFONT font = CreateFontA(-22, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                                     CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

            HFONT oldFont = (HFONT)SelectObject(hdc, font);
            SetBkMode(hdc, TRANSPARENT);

            for (int i = 0; i < N * N; i++)
            {
                int v = g_board[i];
                if (v == 0) continue;

                int x = (i % N) * TILE;
                int y = (i / N) * TILE;

                int sx = ((v - 1) % N) * TILE;
                int sy = ((v - 1) / N) * TILE;

                BitBlt(hdc, x + 2, y + 2, TILE - 4, TILE - 4, src, sx + 2, sy + 2, SRCCOPY);

                char text[8];
                wsprintfA(text, "%d", v);
                RECT shadow = {x + 9, y + 7, x + TILE, y + TILE};
                RECT label = {x + 8, y + 6, x + TILE, y + TILE};
                SetTextColor(hdc, RGB(0, 0, 0));
                DrawTextA(hdc, text, -1, &shadow, DT_LEFT | DT_TOP | DT_SINGLELINE);
                SetTextColor(hdc, RGB(255, 255, 255));
                DrawTextA(hdc, text, -1, &label, DT_LEFT | DT_TOP | DT_SINGLELINE);
            }

            SelectObject(hdc, oldFont);
            DeleteObject(font);
            SelectObject(src, oldBmp);
            DeleteDC(src);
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
                    g_moves++;
                    UpdateTitle(hwnd);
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
                    g_moves = 0;
                    UpdateTitle(hwnd);
                    InvalidateRect(hwnd, NULL, TRUE);
                    break;
                case IDM_EXIT:
                    DestroyWindow(hwnd);
                    break;
                case IDM_ABOUT:
                    DialogBoxA(GetModuleHandle(NULL), MAKEINTRESOURCEA(IDD_ABOUT), hwnd, AboutDlgProc);
                    break;
                case IDM_SAVE:
                {
                    char path[MAX_PATH];
                    BuildPath(path, MAX_PATH, "savegame.dat");

                    SaveData d;
                    memcpy(d.board, g_board, sizeof(g_board));
                    d.moves = g_moves;

                    FILE* f = fopen(path, "wb");
                    if (f && fwrite(&d, sizeof(d), 1, f) == 1)
                        MessageBoxA(hwnd, "Game Saved.", "15 Puzzle", MB_OK | MB_ICONERROR);
                    else
                        MessageBoxA(hwnd, "Could Not Save.", "15 Puzzle", MB_OK | MB_ICONERROR);
                    if (f) fclose(f);
                    break;
                }
                case IDM_LOAD:
                {
                    char path[MAX_PATH];
                    BuildPath(path, MAX_PATH, "savegame.dat");

                    SaveData d;
                    FILE* f = fopen(path, "rb");
                    if (!f || fread(&d, sizeof(d), 1, f) != 1)
                    {
                        MessageBoxA(hwnd, "No Saved Game Found.", "15 Puzzle", MB_OK | MB_ICONERROR);
                        if (f) fclose(f);
                        break;
                    }
                    fclose(f);

                    bool seen[N * N] = {};
                    bool ok = true;
                    for (int i = 0; i < N * N; i++)
                    {
                        int v =d.board[i];
                        if (v < 0 || v >= N * N || seen[v])
                            {
                                ok = false;
                                break;
                            }
                        seen[v] = true;
                    }
                    if (!ok)
                    {
                        MessageBoxA(hwnd, "The Save File is Damaged", "15 Puzzle", MB_OK | MB_ICONERROR);
                        break;
                    }

                memcpy(g_board, d.board, sizeof(g_board));
                g_moves = d.moves;
                UpdateTitle(hwnd);
                InvalidateRect(hwnd, NULL, TRUE);
                break;
                }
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
    g_bmp = LoadBitmapA(hInst, MAKEINTRESOURCEA(IDB_PICTURE));
    if (!g_bmp)
    MessageBoxA(NULL, "Could not load the picture.", "Error", MB_OK | MB_ICONERROR);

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

    UpdateTitle(hwnd);
    ShowWindow(hwnd, nShow);
    UpdateWindow(hwnd);


    MSG msg;
    while (GetMessageA(&msg, NULL, 0, 0) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    DeleteObject(g_bmp);
    FreeLibrary(g_hDLL);
    return (int)msg.wParam;
}
