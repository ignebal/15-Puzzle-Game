#ifndef __MAIN_H__
#define __MAIN_H__

#include <windows.h>

/*  To use this exported function of dll, include this header
 *  in your project.
 */

#ifdef BUILD_DLL
    #define DLL_EXPORT __declspec(dllexport)
#else
    #define DLL_EXPORT __declspec(dllimport)
#endif


#ifdef __cplusplus
extern "C"
{
#endif

void DLL_EXPORT PuzzleReset(int* board, int n);
int DLL_EXPORT PuzzleMove(int* board, int n, int pos);
int DLL_EXPORT PuzzleIsSolved(const int* board, int n);
void DLL_EXPORT PuzzleShuffle(int* board, int n, unsigned int seed);

#ifdef __cplusplus
}
#endif

#endif // __MAIN_H__
