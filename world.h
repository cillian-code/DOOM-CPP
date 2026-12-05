#pragma once
#include "game_state.h"

void LoadLevel(int levelNum);
void RespawnGame();
void DetonateBarrel(int barrelIndex);
void InteractAhead();
void FireWeapon();
bool IsTileWalkable(int x, int y);
void RotateCamera(double angle);
void UpdateGame(double dt, HWND hwnd);