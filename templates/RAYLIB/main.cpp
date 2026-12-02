#include <raylib.h>
//{{INCLUDES}}

int main() {
    InitWindow(800, 600, "{{PROJECT_NAME}}");
    SetTargetFPS(60);

//{{INIT}}

    while (!WindowShouldClose()) {
//{{UPDATE}}

        BeginDrawing();
        ClearBackground(RAYWHITE);
//{{DRAW}}
        EndDrawing();
    }

//{{SHUTDOWN}}
    CloseWindow();
    return 0;
}
