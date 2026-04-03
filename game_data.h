#ifndef GAME_DATA_H
#define GAME_DATA_H

#include "raylib.h"
#include <vector>
#include <map>

inline constexpr int SCREEN_WIDTH = 1280;
inline constexpr int SCREEN_HEIGHT = 720;
inline constexpr int TARGET_FPS = 60;

enum GameState { MENU, PLAYING, UPGRADE_MENU, GAMEOVER };
extern GameState currentState;

struct Entity {
    Vector2 position;
    float radius;
    Color color;
};

struct Hero : public Entity {
    int health;
    float speed;
};

struct Enemy : public Entity {
    float speed;
    bool active;
    int type;
    int hp;
};

struct Projectile : public Entity {
    Vector2 velocity;
    bool active;
    int type;
    float lifeTime;
    Vector2 origin;
    float phase;
};

struct ItemState : public Entity {
    bool active;
    bool isMerging;
    Vector2 mergeTarget;
    int mergeGroup;
    int accumulatedCount;
};

struct HealItem : public ItemState {
    int healAmount;
};

struct UpgradeItem : public ItemState {
    float upgradeAmount;
};

extern Hero hero;
extern std::vector<Enemy> enemies;
extern std::vector<Projectile> projectiles;
extern std::vector<HealItem> healItems;
extern std::vector<UpgradeItem> upgradeItems;

extern int enemiesKilled;
extern int score;
extern int currentLevel;
extern int highScore;

extern float spawnTimer;
extern float healSpawnTimer;
extern float upgradeSpawnTimer;
extern float autoAttackTimer;

extern float manualShootTimer;
extern float currentManualShootRate;
extern float currentSpawnRate;
extern float currentAutoAttackRate;

inline constexpr float HEAL_SPAWN_RATE = 5.0f;
inline constexpr float UPGRADE_SPAWN_RATE = 10.0f;

extern float overhealDecayTimer;
extern float overUpgradeDecayTimer;

extern int healMergeGroupCounter;
extern int upgradeMergeGroupCounter;

extern bool isOverhealed;
extern int overhealPattern;
extern int patternLevels[5];

#endif // GAME_DATA_H
