module main

import raylib
import os

int main() {
    raylib.InitWindow(800, 600, "Hello Smelt!")
    raylib.BeginDrawing()
    raylib.ClearBackground(RAYWHITE)
    raylib.DrawText("Hello from Smelt!", 190, 290, 20, DARKGRAY)
    raylib.EndDrawing()
    
    os.sleep(5)
    
    raylib.CloseWindow()
    
    return 0
}
