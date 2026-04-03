#include "raylib.h"
#include <vector>
#include <cmath>
#include <cstdlib>
#include <algorithm>
#include <map>

const int SCREEN_WIDTH = 1280;
const int SCREEN_HEIGHT = 720;
const int TARGET_FPS = 60;

enum GameState { MENU, PLAYING, UPGRADE_MENU, GAMEOVER };
GameState currentState = MENU;

struct Entity {
    Vector2 position;
    float radius;
    Color color;
};

struct Hero : public Entity {
    int health;
    float speed;
} hero;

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
    bool isMerging = false;
    Vector2 mergeTarget = {0, 0};
    int mergeGroup = 0;
    int accumulatedCount = 1;
};

struct HealItem : public ItemState {
    int healAmount;
};

struct UpgradeItem : public ItemState {
    float upgradeAmount;
};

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

// --- CONTROLE DE DISPARO MANUAL ---
float manualShootTimer = 0.0f;
float currentManualShootRate = 0.15f; // Cadência do tiro ao segurar o clique

float currentSpawnRate = 0.5f; 
float currentAutoAttackRate = 2.0f;

const float HEAL_SPAWN_RATE = 5.0f;
const float UPGRADE_SPAWN_RATE = 10.0f;

float overhealDecayTimer = 0.0f;
float overUpgradeDecayTimer = 0.0f;

int healMergeGroupCounter = 1;
int upgradeMergeGroupCounter = 1;

bool isOverhealed = false;
int overhealPattern = 0;
int patternLevels[5] = {0, 0, 0, 0, 0}; 

void InitGame() {
    hero.position = { (float)SCREEN_WIDTH / 2, (float)SCREEN_HEIGHT / 2 };
    hero.radius = 20.0f;
    hero.color = BLUE;
    hero.health = 100;
    hero.speed = 250.0f;

    enemies.clear();
    projectiles.clear();
    healItems.clear();
    upgradeItems.clear();

    enemiesKilled = 0;
    score = 0;
    currentLevel = 1;
    currentSpawnRate = 0.5f; 
    currentAutoAttackRate = 2.0f;
    spawnTimer = 0.0f;
    healSpawnTimer = 0.0f;
    upgradeSpawnTimer = 0.0f;
    autoAttackTimer = 0.0f;
    manualShootTimer = currentManualShootRate; // Inicializa pronto para atirar
    overhealDecayTimer = 0.0f;
    overUpgradeDecayTimer = 0.0f;
    
    isOverhealed = false;
    for(int i=0; i<5; i++) patternLevels[i] = 0;
}

void SpawnEnemy() {
    Enemy e;
    int type = GetRandomValue(0, 2);
    e.type = type;
    
    if (type == 0) {
        e.radius = 12.0f;
        e.color = RED;
        e.speed = 55.0f + (currentLevel - 1) * 10.0f; 
        e.hp = 1 + (currentLevel / 5);
    } else if (type == 1) {
        e.radius = 10.0f;
        e.color = ORANGE;
        e.speed = 90.0f + (currentLevel - 1) * 15.0f; 
        e.hp = 1 + (currentLevel / 8);
    } else {
        e.radius = 18.0f;
        e.color = MAROON; 
        e.speed = 35.0f + (currentLevel - 1) * 5.0f; 
        e.hp = 3 + (currentLevel / 3);
    }
    e.active = true;

    int edge = GetRandomValue(0, 3);
    if (edge == 0) e.position = { (float)GetRandomValue(0, SCREEN_WIDTH), -e.radius };
    else if (edge == 1) e.position = { (float)SCREEN_WIDTH + e.radius, (float)GetRandomValue(0, SCREEN_HEIGHT) };
    else if (edge == 2) e.position = { (float)GetRandomValue(0, SCREEN_WIDTH), (float)SCREEN_HEIGHT + e.radius };
    else e.position = { -e.radius, (float)GetRandomValue(0, SCREEN_HEIGHT) };

    enemies.push_back(e);
}

void SpawnHealItem() {
    HealItem h;
    h.radius = 15.0f;
    h.color = GREEN;
    h.healAmount = 30;
    h.active = true;
    h.isMerging = false;
    h.accumulatedCount = 1;
    h.position = { (float)GetRandomValue(50, SCREEN_WIDTH - 50), (float)GetRandomValue(50, SCREEN_HEIGHT - 50) };
    healItems.push_back(h);
}

void SpawnUpgradeItem() {
    UpgradeItem u;
    u.radius = 12.0f;
    u.color = PURPLE;
    u.upgradeAmount = 0.1f;
    u.active = true;
    u.isMerging = false;
    u.accumulatedCount = 1;
    u.position = { (float)GetRandomValue(50, SCREEN_WIDTH - 50), (float)GetRandomValue(50, SCREEN_HEIGHT - 50) };
    upgradeItems.push_back(u);
}

void CheckScaling() {
    if (enemiesKilled > 0 && enemiesKilled % 50 == 0) {
        currentLevel++;
        currentSpawnRate = std::max(0.05f, currentSpawnRate - 0.05f); 
    }
}

int main() {
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Hero Siege Survivors - Build 0.1.6");
    SetTargetFPS(TARGET_FPS);

    InitGame();

    while (!WindowShouldClose()) {
        float deltaTime = GetFrameTime();

        switch (currentState) {
            case MENU: {
                if (IsKeyPressed(KEY_ENTER)) {
                    InitGame();
                    currentState = PLAYING;
                }
                break;
            }

            case UPGRADE_MENU: {
                if (IsKeyPressed(KEY_ONE))   { overhealPattern = 0; patternLevels[0]++; currentState = PLAYING; }
                if (IsKeyPressed(KEY_TWO))   { overhealPattern = 1; patternLevels[1]++; currentState = PLAYING; }
                if (IsKeyPressed(KEY_THREE)) { overhealPattern = 2; patternLevels[2]++; currentState = PLAYING; }
                if (IsKeyPressed(KEY_FOUR))  { overhealPattern = 3; patternLevels[3]++; currentState = PLAYING; }
                if (IsKeyPressed(KEY_FIVE))  { overhealPattern = 4; patternLevels[4]++; currentState = PLAYING; }
                break;
            }

            case PLAYING: {
                if (hero.health <= 0) {
                    currentState = GAMEOVER;
                    break;
                }

                if (hero.health > 100 && !isOverhealed) {
                    isOverhealed = true;
                    currentState = UPGRADE_MENU;
                    break; 
                }

                if (hero.health <= 100 && isOverhealed) {
                    isOverhealed = false;
                }

                if (hero.health > 100) {
                    overhealDecayTimer += deltaTime;
                    if (overhealDecayTimer >= 1.0f) {
                        hero.health -= 1;
                        overhealDecayTimer -= 1.0f;
                    }
                }

                if (currentAutoAttackRate < 0.1f) {
                    overUpgradeDecayTimer += deltaTime;
                    if (overUpgradeDecayTimer >= 1.0f) {
                        currentAutoAttackRate += 0.01f; 
                        if (currentAutoAttackRate > 0.1f) currentAutoAttackRate = 0.1f;
                        overUpgradeDecayTimer -= 1.0f;
                    }
                }

                if (IsKeyDown(KEY_W)) hero.position.y -= hero.speed * deltaTime;
                if (IsKeyDown(KEY_S)) hero.position.y += hero.speed * deltaTime;
                if (IsKeyDown(KEY_A)) hero.position.x -= hero.speed * deltaTime;
                if (IsKeyDown(KEY_D)) hero.position.x += hero.speed * deltaTime;

                if (hero.position.x < hero.radius) hero.position.x = hero.radius;
                if (hero.position.x > SCREEN_WIDTH - hero.radius) hero.position.x = SCREEN_WIDTH - hero.radius;
                if (hero.position.y < hero.radius) hero.position.y = hero.radius;
                if (hero.position.y > SCREEN_HEIGHT - hero.radius) hero.position.y = SCREEN_HEIGHT - hero.radius;

                // --- SISTEMA DE DISPARO MANUAL ATUALIZADO (HOLD TO SHOOT) ---
                manualShootTimer += deltaTime;
                if (IsMouseButtonDown(MOUSE_LEFT_BUTTON) && manualShootTimer >= currentManualShootRate) {
                    manualShootTimer = 0.0f; // Reseta o timer
                    
                    Vector2 mousePos = GetMousePosition();
                    float dx = mousePos.x - hero.position.x;
                    float dy = mousePos.y - hero.position.y;
                    float dist = sqrt(dx * dx + dy * dy);

                    if (dist > 0) {
                        Projectile p;
                        p.position = hero.position; p.radius = 6.0f; p.color = YELLOW; p.active = true; 
                        p.type = 0; p.lifeTime = 0.0f;
                        p.velocity = { (dx / dist) * 600.0f, (dy / dist) * 600.0f };
                        projectiles.push_back(p);
                    }
                }

                autoAttackTimer += deltaTime;
                if (autoAttackTimer >= currentAutoAttackRate) {
                    autoAttackTimer = 0.0f;
                    float minDistSqr = 9999999.0f;
                    Enemy* target = nullptr;

                    for (auto& e : enemies) {
                        if (!e.active) continue;
                        float dx = e.position.x - hero.position.x;
                        float dy = e.position.y - hero.position.y;
                        float distSqr = (dx * dx) + (dy * dy);
                        if (distSqr < minDistSqr) {
                            minDistSqr = distSqr;
                            target = &e;
                        }
                    }

                    float baseAngle = GetRandomValue(0, 360) * DEG2RAD;
                    if (target != nullptr) {
                        baseAngle = atan2(target->position.y - hero.position.y, target->position.x - hero.position.x);
                    }

                    if (hero.health <= 100 && target != nullptr) {
                        Projectile p;
                        p.position = hero.position; p.radius = 8.0f; p.color = MAGENTA; p.active = true;
                        p.type = 0; p.lifeTime = 0.0f;
                        p.velocity = { cosf(baseAngle) * 700.0f, sinf(baseAngle) * 700.0f };
                        projectiles.push_back(p);
                    } 
                    else if (hero.health > 100) {
                        int lvl = patternLevels[overhealPattern];
                        if (lvl < 1) lvl = 1; 
                        
                        switch (overhealPattern) {
                            case 0: { 
                                int count = 1 + (lvl * 2); 
                                float spreadAngle = 15.0f * DEG2RAD;
                                int half = count / 2;
                                for (int i = -half; i <= half; i++) {
                                    float a = baseAngle + (i * spreadAngle);
                                    Projectile p; p.position = hero.position; p.radius = 7.0f; p.color = ORANGE; p.active = true; p.type = 0; p.lifeTime = 0.0f;
                                    p.velocity = { cosf(a) * 750.0f, sinf(a) * 750.0f };
                                    projectiles.push_back(p);
                                }
                                break;
                            }
                            case 1: { 
                                int count = 4 + (lvl * 2);
                                float angleStep = (360.0f / count) * DEG2RAD;
                                for (int i = 0; i < count; i++) {
                                    float a = baseAngle + (i * angleStep);
                                    Projectile p; p.position = hero.position; p.radius = 9.0f; p.color = YELLOW; p.active = true; p.type = 0; p.lifeTime = 0.0f;
                                    p.velocity = { cosf(a) * 600.0f, sinf(a) * 600.0f };
                                    projectiles.push_back(p);
                                }
                                break;
                            }
                            case 2: { 
                                int count = lvl;
                                float phaseStep = (360.0f / count) * DEG2RAD;
                                for (int i = 0; i < count; i++) {
                                    Projectile p; p.position = hero.position; p.radius = 12.0f; p.color = PINK; p.active = true; 
                                    p.type = 2; p.lifeTime = 0.0f; p.phase = (i * phaseStep);
                                    projectiles.push_back(p);
                                }
                                break;
                            }
                            case 3: { 
                                int count = lvl;
                                float spread = 10.0f * DEG2RAD;
                                for (int i = 0; i < count; i++) {
                                    float a = baseAngle + (i - count/2.0f) * spread;
                                    Projectile p; p.position = hero.position; p.origin = hero.position; p.radius = 8.0f; p.color = SKYBLUE; p.active = true; 
                                    p.type = 1; p.lifeTime = 0.0f;
                                    p.velocity = { cosf(a) * 500.0f, sinf(a) * 500.0f };
                                    projectiles.push_back(p);
                                }
                                break;
                            }
                            case 4: { 
                                int count = lvl;
                                float spread = 20.0f * DEG2RAD;
                                for(int i = 0; i < count; i++){
                                    float a = baseAngle + (i - count/2.0f) * spread;
                                    Projectile p; p.position = hero.position; p.radius = 10.0f; p.color = LIME; p.active = true; 
                                    p.type = 3; p.lifeTime = 0.0f;
                                    p.velocity = { cosf(a) * 450.0f, sinf(a) * 450.0f };
                                    projectiles.push_back(p);
                                }
                                break;
                            }
                        }
                    }
                }

                spawnTimer += deltaTime;
                if (spawnTimer >= currentSpawnRate) {
                    SpawnEnemy();
                    spawnTimer = 0.0f;
                }
                healSpawnTimer += deltaTime;
                if (healSpawnTimer >= HEAL_SPAWN_RATE) {
                    SpawnHealItem();
                    healSpawnTimer = 0.0f;
                }
                upgradeSpawnTimer += deltaTime;
                if (upgradeSpawnTimer >= UPGRADE_SPAWN_RATE) {
                    SpawnUpgradeItem();
                    upgradeSpawnTimer = 0.0f;
                }

                int availableHeals = 0;
                for (auto& h : healItems) if (h.active && !h.isMerging) availableHeals++;
                
                if (availableHeals >= 10) {
                    Vector2 centroid = {0, 0};
                    int count = 0;
                    for (auto& h : healItems) {
                        if (h.active && !h.isMerging) {
                            centroid.x += h.position.x;
                            centroid.y += h.position.y;
                            count++;
                        }
                    }
                    centroid.x /= count;
                    centroid.y /= count;
                    
                    for (auto& h : healItems) {
                        if (h.active && !h.isMerging) {
                            h.isMerging = true;
                            h.mergeTarget = centroid;
                            h.mergeGroup = healMergeGroupCounter;
                        }
                    }
                    healMergeGroupCounter++;
                }

                std::map<int, int> healGroupCounts;
                for (size_t i = 0; i < healItems.size(); i++) {
                    if (!healItems[i].active || !healItems[i].isMerging) continue;
                    
                    float dx = healItems[i].mergeTarget.x - healItems[i].position.x;
                    float dy = healItems[i].mergeTarget.y - healItems[i].position.y;
                    float dist = sqrt(dx*dx + dy*dy);
                    if (dist > 1.0f) {
                        float speed = 250.0f;
                        healItems[i].position.x += (dx/dist) * speed * deltaTime;
                        healItems[i].position.y += (dy/dist) * speed * deltaTime;
                    }
                    
                    for (size_t j = i + 1; j < healItems.size(); j++) {
                        if (healItems[j].active && healItems[j].isMerging && healItems[j].mergeGroup == healItems[i].mergeGroup) {
                            float cx = healItems[i].position.x - healItems[j].position.x;
                            float cy = healItems[i].position.y - healItems[j].position.y;
                            if (sqrt(cx*cx + cy*cy) < (healItems[i].radius + healItems[j].radius)) {
                                healItems[i].healAmount += healItems[j].healAmount;
                                healItems[i].accumulatedCount += healItems[j].accumulatedCount;
                                float newRadius = 15.0f + std::log10(healItems[i].accumulatedCount) * 45.0f;
                                healItems[i].radius = std::min(80.0f, newRadius);
                                healItems[j].active = false;
                            }
                        }
                    }
                    if (healItems[i].active) healGroupCounts[healItems[i].mergeGroup]++;
                }

                for (auto& h : healItems) {
                    if (h.active && h.isMerging && healGroupCounts[h.mergeGroup] == 1) {
                        h.isMerging = false;
                    }
                }

                int availableUpgrades = 0;
                for (auto& u : upgradeItems) if (u.active && !u.isMerging) availableUpgrades++;
                
                if (availableUpgrades >= 10) {
                    Vector2 centroid = {0, 0};
                    int count = 0;
                    for (auto& u : upgradeItems) {
                        if (u.active && !u.isMerging) {
                            centroid.x += u.position.x;
                            centroid.y += u.position.y;
                            count++;
                        }
                    }
                    centroid.x /= count;
                    centroid.y /= count;
                    
                    for (auto& u : upgradeItems) {
                        if (u.active && !u.isMerging) {
                            u.isMerging = true;
                            u.mergeTarget = centroid;
                            u.mergeGroup = upgradeMergeGroupCounter;
                        }
                    }
                    upgradeMergeGroupCounter++;
                }

                std::map<int, int> upgradeGroupCounts;
                for (size_t i = 0; i < upgradeItems.size(); i++) {
                    if (!upgradeItems[i].active || !upgradeItems[i].isMerging) continue;
                    
                    float dx = upgradeItems[i].mergeTarget.x - upgradeItems[i].position.x;
                    float dy = upgradeItems[i].mergeTarget.y - upgradeItems[i].position.y;
                    float dist = sqrt(dx*dx + dy*dy);
                    if (dist > 1.0f) {
                        float speed = 250.0f;
                        upgradeItems[i].position.x += (dx/dist) * speed * deltaTime;
                        upgradeItems[i].position.y += (dy/dist) * speed * deltaTime;
                    }
                    
                    for (size_t j = i + 1; j < upgradeItems.size(); j++) {
                        if (upgradeItems[j].active && upgradeItems[j].isMerging && upgradeItems[j].mergeGroup == upgradeItems[i].mergeGroup) {
                            float cx = upgradeItems[i].position.x - upgradeItems[j].position.x;
                            float cy = upgradeItems[i].position.y - upgradeItems[j].position.y;
                            if (sqrt(cx*cx + cy*cy) < (upgradeItems[i].radius + upgradeItems[j].radius)) {
                                upgradeItems[i].upgradeAmount += upgradeItems[j].upgradeAmount;
                                upgradeItems[i].accumulatedCount += upgradeItems[j].accumulatedCount;
                                float newRadius = 12.0f + std::log10(upgradeItems[i].accumulatedCount) * 45.0f;
                                upgradeItems[i].radius = std::min(80.0f, newRadius);
                                upgradeItems[j].active = false;
                            }
                        }
                    }
                    if (upgradeItems[i].active) upgradeGroupCounts[upgradeItems[i].mergeGroup]++;
                }

                for (auto& u : upgradeItems) {
                    if (u.active && u.isMerging && upgradeGroupCounts[u.mergeGroup] == 1) {
                        u.isMerging = false;
                    }
                }

                for (auto& p : projectiles) {
                    if (!p.active) continue;
                    p.lifeTime += deltaTime;

                    if (p.type == 0 || p.type == 3) { 
                        p.position.x += p.velocity.x * deltaTime;
                        p.position.y += p.velocity.y * deltaTime;
                    } 
                    else if (p.type == 1) { 
                        Vector2 forward = p.velocity;
                        float len = sqrt(forward.x * forward.x + forward.y * forward.y);
                        Vector2 right = { -forward.y / len, forward.x / len };
                        
                        p.origin.x += p.velocity.x * deltaTime;
                        p.origin.y += p.velocity.y * deltaTime;
                        
                        float amplitude = 40.0f;
                        float freq = 15.0f;
                        p.position.x = p.origin.x + right.x * sinf(p.lifeTime * freq) * amplitude;
                        p.position.y = p.origin.y + right.y * sinf(p.lifeTime * freq) * amplitude;
                    }
                    else if (p.type == 2) { 
                        float orbitRadius = 80.0f;
                        float orbitSpeed = 5.0f;
                        p.position.x = hero.position.x + cosf(p.lifeTime * orbitSpeed + p.phase) * orbitRadius;
                        p.position.y = hero.position.y + sinf(p.lifeTime * orbitSpeed + p.phase) * orbitRadius;
                        
                        if (p.lifeTime > 4.0f) p.active = false; 
                    }

                    if (p.position.x < -100 || p.position.x > SCREEN_WIDTH + 100 || p.position.y < -100 || p.position.y > SCREEN_HEIGHT + 100) p.active = false;

                    for (auto& e : enemies) {
                        if (!e.active) continue;
                        float dx = p.position.x - e.position.x;
                        float dy = p.position.y - e.position.y;
                        float hitRadius = (p.type == 3) ? (p.radius * 2.5f) : p.radius;

                        if (sqrt(dx * dx + dy * dy) < (hitRadius + e.radius)) {
                            e.hp--;
                            if (p.type != 2) p.active = false;
                            if (e.hp <= 0) {
                                e.active = false;
                                enemiesKilled++;
                                int points = 10;
                                if (e.type == 1) points = 20;
                                else if (e.type == 2) points = 30;
                                score += points;
                                CheckScaling();
                            }
                            if (p.type != 2) break; 
                        }
                    }
                }

                for (auto& e : enemies) {
                    if (!e.active) continue;
                    float dx = hero.position.x - e.position.x;
                    float dy = hero.position.y - e.position.y;
                    float distance = sqrt(dx * dx + dy * dy);

                    if (distance > 0) {
                        e.position.x += (dx / distance) * e.speed * deltaTime;
                        e.position.y += (dy / distance) * e.speed * deltaTime;
                    }

                    if (distance < (hero.radius + e.radius)) {
                        hero.health -= 10;
                        e.active = false;
                    }
                }

                for (auto& h : healItems) {
                    if (!h.active || h.isMerging) continue;
                    float dx = hero.position.x - h.position.x;
                    float dy = hero.position.y - h.position.y;
                    if (sqrt(dx * dx + dy * dy) < (hero.radius + h.radius)) {
                        
                        if (h.accumulatedCount == 1) {
                            if (hero.health < 100) {
                                hero.health = std::min(100, hero.health + h.healAmount);
                                h.active = false;
                            }
                        } else {
                            hero.health += h.healAmount; 
                            h.active = false;
                        }
                    }
                }

                for (auto& u : upgradeItems) {
                    if (!u.active || u.isMerging) continue;
                    float dx = hero.position.x - u.position.x;
                    float dy = hero.position.y - u.position.y;
                    if (sqrt(dx * dx + dy * dy) < (hero.radius + u.radius)) {
                        currentAutoAttackRate -= u.upgradeAmount; 
                        u.active = false;
                    }
                }

                projectiles.erase(std::remove_if(projectiles.begin(), projectiles.end(), [](const Projectile& p){ return !p.active; }), projectiles.end());
                enemies.erase(std::remove_if(enemies.begin(), enemies.end(), [](const Enemy& e){ return !e.active; }), enemies.end());
                healItems.erase(std::remove_if(healItems.begin(), healItems.end(), [](const HealItem& h){ return !h.active; }), healItems.end());
                upgradeItems.erase(std::remove_if(upgradeItems.begin(), upgradeItems.end(), [](const UpgradeItem& u){ return !u.active; }), upgradeItems.end());

                break;
            }

            case GAMEOVER: {
                if (score > highScore) highScore = score;
                if (IsKeyPressed(KEY_R)) {
                    InitGame();
                    currentState = PLAYING;
                }
                break;
            }
        }

        BeginDrawing();
        ClearBackground(BLACK);

        if (currentState == PLAYING || currentState == UPGRADE_MENU) {
            for (const auto& h : healItems) {
                float alphaFactor = 1.0f - ((h.radius - 15.0f) / 65.0f) * 0.75f;
                if (alphaFactor < 0.25f) alphaFactor = 0.25f;
                Color drawColor = h.isMerging ? (GetTime() * 10 - (int)(GetTime() * 10) > 0.5 ? Fade(WHITE, alphaFactor) : Fade(GREEN, alphaFactor)) : Fade(h.color, alphaFactor);
                DrawCircleV(h.position, h.radius, drawColor);
            }
            for (const auto& u : upgradeItems) {
                float alphaFactor = 1.0f - ((u.radius - 12.0f) / 68.0f) * 0.75f;
                if (alphaFactor < 0.25f) alphaFactor = 0.25f;
                Color drawColor = u.isMerging ? (GetTime() * 10 - (int)(GetTime() * 10) > 0.5 ? Fade(WHITE, alphaFactor) : Fade(PURPLE, alphaFactor)) : Fade(u.color, alphaFactor);
                DrawCircleV(u.position, u.radius, drawColor);
            }
            for (const auto& p : projectiles) {
                DrawCircleV(p.position, p.radius, p.color);
                if (p.type == 3) {
                    Vector2 sat1 = { p.position.x + cosf(GetTime() * 10.0f) * 15.0f, p.position.y + sinf(GetTime() * 10.0f) * 15.0f };
                    Vector2 sat2 = { p.position.x + cosf(GetTime() * 10.0f + PI) * 15.0f, p.position.y + sinf(GetTime() * 10.0f + PI) * 15.0f };
                    DrawCircleV(sat1, p.radius * 0.5f, WHITE);
                    DrawCircleV(sat2, p.radius * 0.5f, WHITE);
                }
            }
            for (const auto& e : enemies) DrawCircleV(e.position, e.radius, e.color);
            DrawCircleV(hero.position, hero.radius, hero.color);

            DrawText(TextFormat("Integridade do HUB: %d%%", hero.health), 20, 20, 20, hero.health > 100 ? SKYBLUE : GREEN);
            DrawText(TextFormat("Inimigos Abatidos: %d", enemiesKilled), 20, 50, 20, LIGHTGRAY);
            DrawText(TextFormat("Spawn Rate: %.2fs", currentSpawnRate), 20, 80, 20, RED);
            DrawText(TextFormat("Auto-Attack Rate: %.2fs", currentAutoAttackRate), 20, 110, 20, currentAutoAttackRate < 0.1f ? SKYBLUE : PURPLE);
            DrawText(TextFormat("Nivel: %d", currentLevel), 20, 140, 20, YELLOW);
            DrawText(TextFormat("Pontuacao: %d", score), 20, 170, 20, WHITE);
            DrawText(TextFormat("Recorde: %d", highScore), 20, 200, 20, GOLD);
        }

        switch (currentState) {
            case MENU: {
                DrawText("HERO SIEGE SURVIVORS", SCREEN_WIDTH/2 - 250, SCREEN_HEIGHT/2 - 50, 40, RAYWHITE);
                DrawText("Pressione [ENTER] para Iniciar", SCREEN_WIDTH/2 - 180, SCREEN_HEIGHT/2 + 20, 20, LIGHTGRAY);
                break;
            }
            case UPGRADE_MENU: {
                DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.8f));
                DrawText(">>> SOBRECARGA ALCANCADA <<<", SCREEN_WIDTH/2 - 230, 100, 30, SKYBLUE);
                DrawText("Selecione seu Padrao de Tiro:", SCREEN_WIDTH/2 - 200, 160, 25, WHITE);

                DrawText(TextFormat("[1] SPRAY     (Nv. %d)", patternLevels[0]), SCREEN_WIDTH/2 - 150, 250, 20, ORANGE);
                DrawText(TextFormat("[2] RADIAL    (Nv. %d)", patternLevels[1]), SCREEN_WIDTH/2 - 150, 300, 20, YELLOW);
                DrawText(TextFormat("[3] ORBIT     (Nv. %d)", patternLevels[2]), SCREEN_WIDTH/2 - 150, 350, 20, PINK);
                DrawText(TextFormat("[4] WAVE      (Nv. %d)", patternLevels[3]), SCREEN_WIDTH/2 - 150, 400, 20, SKYBLUE);
                DrawText(TextFormat("[5] SATELLITE (Nv. %d)", patternLevels[4]), SCREEN_WIDTH/2 - 150, 450, 20, LIME);
                break;
            }
            case GAMEOVER: {
                DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.8f));
                DrawText("FALHA CRITICA. O NUCLEO FOI COMPROMETIDO.", SCREEN_WIDTH/2 - 350, SCREEN_HEIGHT/2 - 50, 30, RED);
                DrawText(TextFormat("Total Abatido: %d", enemiesKilled), SCREEN_WIDTH/2 - 100, SCREEN_HEIGHT/2, 20, LIGHTGRAY);
                DrawText(TextFormat("Pontuacao Final: %d", score), SCREEN_WIDTH/2 - 120, SCREEN_HEIGHT/2 + 30, 20, YELLOW);
                DrawText(TextFormat("Recorde: %d", highScore), SCREEN_WIDTH/2 - 80, SCREEN_HEIGHT/2 + 60, 20, GOLD);
                DrawText("Pressione [R] para Reiniciar", SCREEN_WIDTH/2 - 160, SCREEN_HEIGHT/2 + 90, 20, RAYWHITE);
                break;
            }
            case PLAYING: break; 
        }

        EndDrawing();
    }

    CloseWindow();
    return 0;
}