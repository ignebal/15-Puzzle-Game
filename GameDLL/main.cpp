#include "main.h"
#include <cstdlib>

extern "C" DLL_EXPORT void PuzzleReset(int* board, int n)
{
    for (int i = 0; i < n * n - 1; i++)
        board[i] = i + 1;
    board[n * n - 1] = 0;
}

extern "C" DLL_EXPORT int PuzzleMove(int* board, int n, int pos)
{
    int empty = -1;
    for (int i = 0; i < n * n; i++)
        if (board[i] == 0)
        {
            empty = i;
            break;
        }

    if (pos < 0 || pos >= n * n || pos == empty)
        return 0;

    int diff = pos - empty;
    bool aboveOrBelow = (diff == n || diff == -n);
    bool leftOrRight = (diff == 1 || diff == -1) && (pos / n == empty / n);

    if (!aboveOrBelow && !leftOrRight)
        return 0;

    board[empty] = board[pos];
    board[pos] = 0;
    return 1;
}

extern "C" DLL_EXPORT int PuzzleIsSolved(const int* board, int n)
{
    for (int i = 0; i < n * n - 1; i++)
        if (board[i] != i + 1)
            return 0;
    return board[n * n - 1] == 0;
}

extern "C" DLL_EXPORT void PuzzleShuffle(int* board, int n, unsigned int seed)
{
    srand(seed);
    PuzzleReset(board, n);

    do
    {
        for (int step = 0; step < 200; step++)
        {
            int empty = 0;
            for (int i = 0; i < n * n; i++)
                if (board[i] == 0)
                {
                    empty = i;
                    break;
                }

            int row = empty / n, col = empty % n;
            int neighbours[4];
            int count = 0;
            //above
            if (row > 0)
                neighbours[count++] = empty - n;
            //below
            if (row < n - 1)
                neighbours[count++] = empty + n;
            //left
            if (col > 0)
                neighbours[count++] = empty - 1;
            //right
            if (col < n - 1)
                neighbours[count++] = empty + 1;

            PuzzleMove(board, n, neighbours[rand() % count]);
        }
    }while (PuzzleIsSolved(board, n));
}

extern "C" DLL_EXPORT BOOL APIENTRY DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpvReserved)
{
    switch (fdwReason)
    {
        case DLL_PROCESS_ATTACH:
            // attach to process
            // return FALSE to fail DLL load
            break;

        case DLL_PROCESS_DETACH:
            // detach from process
            break;

        case DLL_THREAD_ATTACH:
            // attach to thread
            break;

        case DLL_THREAD_DETACH:
            // detach from thread
            break;
    }
    return TRUE; // succesful
}
