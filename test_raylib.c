#include "raylib.h"

int main() {
    InitWindow(800, 600, "Hello Smelt!");
    
    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground((Color){30, 30, 30, 255});
        DrawText("Hello from Smelt + Raylib!", 190, 290, 20, WHITE);
        EndDrawing();
    }
    
    CloseWindow();
    return 0;
}
