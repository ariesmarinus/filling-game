#include <stdio.h>
#include <raylib.h>
int main()
{
    printf("Hello, world!\n");

    const int width = 1200;
    const int height = 850;
    const int ground_height = 200;


    InitWindow(width, height, "game");
    SetTargetFPS(60);

    const Color background_color = {
        .r = 0,
        .g = 200,
        .b = 255,
        .a = 255
    };
    const Color ground_colour = {
        .r = 140,
        .g = 255,
        .b = 0,
        .a = 255
    };

    while (!WindowShouldClose())
    {
        BeginDrawing();
            ClearBackground(background_color);
            DrawRectangle(0, height - ground_height, width, ground_height, ground_colour);

        EndDrawing();
    }
    
    CloseWindow();


    return 0;
}