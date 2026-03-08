module main

extern "raylib.h" {
    fn InitWindow(i32, i32, str)
    fn WindowShouldClose() -> bool
    fn BeginDrawing()
    fn ClearBackground(i32)
    fn DrawText(str, i32, i32, i32, i32)
    fn EndDrawing()
    fn CloseWindow()
}

fn main() {
    InitWindow(800, 600, "Hello Smelt!")
    
    while !WindowShouldClose() {
        BeginDrawing()
        ClearBackground(0x1e1e1e)
        DrawText("Hello from Smelt + Raylib!", 190, 290, 20, 0xffffff)
        EndDrawing()
    }
    
    CloseWindow()
}
