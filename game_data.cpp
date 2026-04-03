#include "game_data.h"

GameState currentState = MENU;

Hero hero;
std::vector<Enemy> enemies;
std::vector<Projectile> projectiles;
std::vector<HealItem> healItems;
std::vector<UpgradeItem> upgradeItems;

int enemiesKilled = 0;
int score = 0;
int currentLevel = 1;
int highScore = 0;

float spawnTimer = 0.0f;
float healSpawnTimer = 0.0f;
float upgradeSpawnTimer = 0.0f;
float autoAttackTimer = 0.0f;

float manualShootTimer = 0.0f;
float currentManualShootRate = 0.15f;
float currentSpawnRate = 0.5f;
float currentAutoAttackRate = 2.0f;

float overhealDecayTimer = 0.0f;
float overUpgradeDecayTimer = 0.0f;

int healMergeGroupCounter = 1;
int upgradeMergeGroupCounter = 1;

bool isOverhealed = false;
int overhealPattern = 0;
int patternLevels[5] = {0, 0, 0, 0, 0};
