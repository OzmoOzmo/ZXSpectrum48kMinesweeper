/*
 * Minesweeper for ZX Spectrum / Z88DK
 *
 * Uses some sprites from the DStar demo - otherwise all original code.
 * 
 * Ambrose Clarke - July 2026
 * 
 */

#include <stdio.h>
#include <games.h>
#include <stdlib.h>
#include <graphics.h>
#include <conio.h>

#ifdef SOUND
#include <sound.h>
#endif

#ifndef spritesize
#define spritesize 16
#endif

#define spritemem 34

#include "MSweep.h"

int startMines = STARTMINECOUNT;
unsigned char mineBoard[144];
unsigned char visibleBoard[144];
unsigned char cursorPos;
int totalMines;
unsigned char gameOver;
unsigned char gameWon;
unsigned char flagsLeft;

void main()
{
    SetupLevel();
    DrawBoard();
    while (1)
    {
        Gamekeys();
    }
}

void MoveCursor(char plusx, char plusy)
{
    int x = cursorPos % N_COLS;
    int y = cursorPos / N_COLS;

    x += plusx;
    y += plusy;
    if (x < 0) x = 0;
    if (x >= N_COLS) x = N_COLS - 1;
    if (y < 0) y = 0;
    if (y >= N_ROWS) y = N_ROWS - 1;

    cursorPos = (unsigned char)(y * N_COLS + x);
}

void ToggleFlag(unsigned char pos)
{
    if (gameOver) return;
    if (visibleBoard[pos] == TILE_HIDDEN)
    {
        if (flagsLeft == 0) return;
        visibleBoard[pos] = TILE_FLAGGED;
        flagsLeft--;
        DrawCell(pos);
        DrawStatus();
    }
    else if (visibleBoard[pos] == TILE_FLAGGED)
    {
        visibleBoard[pos] = TILE_HIDDEN;
        flagsLeft++;
        DrawCell(pos);
        DrawStatus();
    }
}

void RevealAllMines(void)
{
    int i;
    for (i = 0; i < N_CELLS; i++)
    {
        if (mineBoard[i] == MINE)
        {
            visibleBoard[i] = TILE_REVEALED;
            DrawCell((unsigned char)i);
        }
    }
}

void FloodReveal(unsigned char start)
{
    unsigned char queue[N_CELLS];
    unsigned char head = 0;
    unsigned char tail = 0;
    unsigned char pos;
    unsigned char next;
    int x, y;
    int dx, dy;
    int nx, ny;

    queue[tail++] = start;
    visibleBoard[start] = TILE_REVEALED;
    DrawCell(start);

    while (head < tail)
    {
        pos = queue[head++];

        if (mineBoard[pos] != 0) continue;

        x = pos % N_COLS;
        y = pos / N_COLS;

        for (dy = -1; dy <= 1; dy++)
        {
            for (dx = -1; dx <= 1; dx++)
            {
                nx = x + dx;
                ny = y + dy;
                if (nx < 0 || nx >= N_COLS || ny < 0 || ny >= N_ROWS) continue;
                next = (unsigned char)(ny * N_COLS + nx);
                if (visibleBoard[next] != TILE_HIDDEN) continue;
                if (mineBoard[next] == MINE) continue;
                visibleBoard[next] = TILE_REVEALED;
                DrawCell(next);
                if (mineBoard[next] == 0)
                {
                    queue[tail++] = next;
                }
            }
        }
    }
}

char RevealCell(unsigned char pos)
{
    unsigned char before = visibleBoard[pos];

    if (gameOver) return FALSE;
    if (visibleBoard[pos] != TILE_HIDDEN) return FALSE;
    if (mineBoard[pos] == MINE)
    {
        visibleBoard[pos] = TILE_REVEALED;
        gameOver = TRUE;
        RevealAllMines();
        return TRUE;
    }

    if (mineBoard[pos] == 0)
    {
        FloodReveal(pos);
    }
    else
    {
        visibleBoard[pos] = TILE_REVEALED;
        DrawCell(pos);
    }

    if (mineBoard[pos] != MINE && CheckWin())
    {
        WinMessage();
    }

    return visibleBoard[pos] != before;
}

void PlaceMines(void)
{
    unsigned int seed = 0x1234;
    unsigned char placed = 0;
    unsigned char pos;

    while (placed < totalMines)
    {
        seed = (seed * 251 + 17) & 0xffff;
        pos = (unsigned char)((seed >> 1) % N_CELLS);
        if (mineBoard[pos] != MINE)
        {
            mineBoard[pos] = MINE;
            placed++;
        }
    }
}

unsigned char CountAdjacentMines(unsigned char pos)
{
    int x = pos % N_COLS;
    int y = pos / N_COLS;
    unsigned char count = 0;
    int dx, dy;
    int nx, ny;
    unsigned char check;

    for (dy = -1; dy <= 1; dy++)
    {
        for (dx = -1; dx <= 1; dx++)
        {
            if (dx == 0 && dy == 0) continue;
            nx = x + dx;
            ny = y + dy;
            if (nx < 0 || nx >= N_COLS || ny < 0 || ny >= N_ROWS) continue;
            check = (unsigned char)(ny * N_COLS + nx);
            if (mineBoard[check] == MINE) count++;
        }
    }
    return count;
}

void ComputeAdjacentCounts(void)
{
    int i;
    for (i = 0; i < N_CELLS; i++)
    {
        if (mineBoard[i] != MINE)
        {
            mineBoard[i] = CountAdjacentMines((unsigned char)i);
        }
    }
}
void WinMessage(void)
{
    clg();
    puts("All mines cleared!");
    puts("Press a key for next level");
    getk();
    startMines += 4;
    if (startMines > MAXMINES) startMines = MAXMINES;
    SetupLevel();
    DrawBoard();
}
void SetupLevel(void)
{
    int i;

    gameOver = FALSE;
    gameWon = FALSE;
    totalMines = startMines;
    flagsLeft = (unsigned char)totalMines;
    cursorPos = 0;

    for (i = 0; i < N_CELLS; i++)
    {
        mineBoard[i] = 0;
        visibleBoard[i] = TILE_HIDDEN;
    }

    PlaceMines();
    ComputeAdjacentCounts();

#ifdef SOUND
    bit_fx4(1);
#endif
}

char CheckWin(void)
{
    int i;
    for (i = 0; i < N_CELLS; i++)
    {
        if (mineBoard[i] != MINE && visibleBoard[i] != TILE_REVEALED)
        {
            return FALSE;
        }
    }
    return TRUE;
}

void DrawCursor(void)
{
    int x = cursorPos % N_COLS;
    int y = cursorPos / N_COLS;
    putsprite(spr_or, x * spritesize, y * spritesize, sprites + (spritemem * 4));
}

void DrawStatus(void)
{
    //return; // doesnt work - so remove for now...need lookup how to move text
    int x = cursorPos % N_COLS;
    int y = cursorPos / N_COLS;
    int statusX = 9;
    int statusY = 22;

    //clga(0, N_ROWS * spritesize, 256, spritesize);
    //gotoxy(statusX, statusY);
    //printf("Flags:%2u  X:%2u Y:%2u", flagsLeft, x, y);
}

void DrawCell(unsigned char pos)
{
    int x = pos % N_COLS;
    int y = pos / N_COLS;
    unsigned char state = visibleBoard[pos];

    clga(x * spritesize, y * spritesize, spritesize, spritesize);

    if (state == TILE_HIDDEN)
    {
        putsprite(spr_or, x * spritesize, y * spritesize, sprites + (spritemem * 1));
    }
    else if (state == TILE_FLAGGED)
    {
        putsprite(spr_or, x * spritesize, y * spritesize, sprites + (spritemem * 1));
        putsprite(spr_or, x * spritesize, y * spritesize, sprites + (spritemem * 2));
    }
    else if (state == TILE_REVEALED)
    {
        if (mineBoard[pos] == MINE)
        {
            putsprite(spr_or, x * spritesize, y * spritesize, sprites + (spritemem * 3));
        }
        else if (mineBoard[pos] == 0)
        {
            putsprite(spr_or, x * spritesize, y * spritesize, sprites + (spritemem * 0));
        }
        else
        {
            putsprite(spr_or, x * spritesize, y * spritesize, sprites + (spritemem * 0));
            putsprite(spr_or, x * spritesize, y * spritesize, sprites + (spritemem * (4 + mineBoard[pos])));
        }
    }
}

void DrawBoard(void)
{
    int i;

    clg();

    for (i = 0; i < N_CELLS; i++)
    {
        DrawCell((unsigned char)i);
    }

    DrawCursor();
    DrawStatus();
}

char Gamekeys(void)
{
    char key;
    unsigned char beforeCursor = cursorPos;

    key = getk();
    switch (key)
    {
        case K_DOWN:
            DrawCell(beforeCursor);
            MoveCursor(0, +1);
            DrawCursor();
            return FALSE;
        case K_UP:
            DrawCell(beforeCursor);
            MoveCursor(0, -1);
            DrawCursor();
            return FALSE;
        case K_RIGHT:
            DrawCell(beforeCursor);
            MoveCursor(+1, 0);
            DrawCursor();
            return FALSE;
        case K_LEFT:
            DrawCell(beforeCursor);
            MoveCursor(-1, 0);
            DrawCursor();
            return FALSE;
        case K_FLAG:
        case 'f':
        case 'F':
            ToggleFlag(cursorPos);
            DrawCursor();
            return FALSE;
        case K_SWITCH:
            RevealCell(cursorPos);
            DrawCursor();
            return FALSE;
        case K_CLEAR:
            SetupLevel();
            DrawBoard();
            return FALSE;
        case K_EXIT:
            exit(0);
            break;
        default:
            return FALSE;
    }
}
