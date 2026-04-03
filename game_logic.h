#ifndef GAME_LOGIC_H
#define GAME_LOGIC_H

#include "game_data.h"

void InitGame();
void SpawnEnemy();
void SpawnHealItem();
void SpawnUpgradeItem();
void CheckScaling();
void UpdatePlaying(float deltaTime);
void UpdateGame(float deltaTime);
void DrawGame();

#endif // GAME_LOGIC_H
