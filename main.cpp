#include "raylib.h"
#include "game_data.h"
#include "game_logic.h"

int main() {
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Hero Siege Survivors - Build 0.1.6");
    SetTargetFPS(TARGET_FPS);

    InitGame();

    while (!WindowShouldClose()) {
        float deltaTime = GetFrameTime();

        UpdateGame(deltaTime);

        BeginDrawing();
        ClearBackground(BLACK);

        DrawGame();

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
