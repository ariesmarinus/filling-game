#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <raylib.h>
#include <math.h>
enum whale_type_e
{
    WHALE_TYPE_BLUE,
    WHALE_TYPE_MINKY,
    WHALE_TYPE_HUMPBACK,
    WHALE_TYPE_BELUGA,
    WHALE_TYPE_SPERM
};

typedef struct colour_s
{
    unsigned char red;
    unsigned char green;
    unsigned char blue;
} colour_t;

typedef struct whale_s // struct name - whale_s
{
    const char* name;
    float size;
    colour_t colour;
    unsigned char type;
} whale_t; // type name for struct, whale_t

typedef struct coord_s
{
    double real;
    double imag;
} coord_t;

typedef struct screen_s
{
    int screen_width;
    int screen_height;
    double complex_width;
    double complex_height;
    double complex_centre_real;
    double complex_centre_imag;
} screen_t;

typedef int hello;

// typedef <name 1> <name 2>, says that name 2 is now the name for whatever name 1 is

// static - function is only used within the file it is defined
// inline - suggests to the compiler to inline function, where inlining is the process of copying the code of the function to where it is called
static inline double add(double first, double second);

static inline void MakeWhale(whale_t* whale, const char* name, unsigned char type);
static inline colour_t in_mandelbrot(double c_real, double c_imaginary);
static inline coord_t pixel_to_complex(int pixel_x, int pixel_y, const screen_t* screen);
static inline colour_t find_colour(float grey_scale);
static inline void update_mandel(colour_t* pixels, const screen_t* screen);

int main()
{
    const int width = 800;
    const int height = 450;

    SetTraceLogLevel(LOG_WARNING);
    InitWindow(width, height, "the window");
    Image tmp_image = GenImageColor(width, height, BLANK);
    ImageFormat(&tmp_image, PIXELFORMAT_UNCOMPRESSED_R8G8B8);
    Texture texture = LoadTextureFromImage(tmp_image);
    UnloadImage(tmp_image);
    SetTargetFPS(60);
    int square_x = 190;
    int square_y = 300;

    const int n_pixels = width * height;
    colour_t* pixels = malloc(n_pixels * sizeof(colour_t));

    //   5
    // xxxxx
    // xxxxx 3
    // xxxxx
    //
    //        V 6 / 5 -> 1
    // xxxxx xxxxx xxxxx

    // some function which converts from pixel coordinates to complex plane coordinates
    // we need:
    // 
    // left edge -> real value
    // right edge -> real value
    // top edge -> imaginary value
    // bottom edge -> imaginary value
    const double aspect_ratio = (double)width / (double)height;

    screen_t screen;
    screen.complex_centre_real = -0.5;
    screen.complex_centre_imag = 0.0;
    screen.complex_width = 3.0;
    screen.complex_height = screen.complex_width / aspect_ratio;
    screen.screen_width = width;
    screen.screen_height = height;

    update_mandel(pixels, &screen);

    UpdateTexture(texture, pixels);

    while (!WindowShouldClose())
    {
        BeginDrawing();
            ClearBackground(BLUE);
            DrawText("Hello", 190, 200, 20, GREEN);
            DrawRectangle(square_x, square_y, 50, 50, PINK);
            if (IsKeyDown(KEY_D))
            {
                square_x = (square_x + 10) % width;
            }
            if (IsKeyDown(KEY_A))
            {
                square_x = (square_x - 10) % width;
            }
            if (IsKeyDown(KEY_W))
            {
                square_y = (square_y - 10) % height;
            }
            if (IsKeyDown(KEY_S))
            {
                square_y = (square_y + 10) % height;
            }

            DrawTexture(texture, 0, 0, WHITE);
        EndDrawing();

        if ( IsMouseButtonPressed(MOUSE_BUTTON_LEFT) )
        {
            const Vector2 mouse_position = GetMousePosition();
            const coord_t mouse_click = pixel_to_complex((int)mouse_position.x, (int)mouse_position.y, &screen);

            screen.complex_centre_real = mouse_click.real;
            screen.complex_centre_imag = mouse_click.imag;
            screen.complex_width *= 0.5;
            screen.complex_height = screen.complex_width / aspect_ratio;

            update_mandel(pixels, &screen);
            UpdateTexture(texture, pixels);
        }

        if ( IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) )
        {
            const Vector2 mouse_position = GetMousePosition();
            const coord_t mouse_click = pixel_to_complex((int)mouse_position.x, (int)mouse_position.y, &screen);

            screen.complex_centre_real = mouse_click.real;
            screen.complex_centre_imag = mouse_click.imag;
            screen.complex_width *= 4.0;
            screen.complex_height = screen.complex_width / aspect_ratio;

            update_mandel(pixels, &screen);
            UpdateTexture(texture, pixels);
        }
    }
    free(pixels);
    UnloadTexture(texture);
    CloseWindow();
    return 0;
}

static inline void MakeWhale(whale_t* whale, const char* name, unsigned char type)
{
    memset(whale, 0, sizeof(whale_t));
    whale->name = name;
    whale->type = type;
}

static inline double add(double first, double second)
{
    return first + second;
}

static inline void update_mandel(colour_t* pixels, const screen_t* screen)
{
    const int n_pixels = screen->screen_width * screen->screen_height;
    for ( int i = 0; i < n_pixels; i++ )
    {
        const int row = i % screen->screen_width;    
        const int col = i / screen->screen_width;

        const coord_t coordinates = pixel_to_complex(row, col, screen);
        pixels[i]  = in_mandelbrot(coordinates.real, coordinates.imag);
    }
}

static inline colour_t in_mandelbrot(double c_real, double c_imaginary)
{
    // mandelbrot set
    // z_n+1 = z_n^2 + c

    // |z| -> (complex) magnitude of z

    // z = a + ib
    // z = z_real + i * z_imaginary
    // z = (a,b)

    // a = z_real
    // b = z_imaginary

    // z^2 = (a+ib)(a+ib) = a^2 - b^2 + 2abi
    double z_real = 0;
    double z_imaginary = 0;

    const int iterations = 1000;
    for (int n = 0; n < iterations; n++)
    {
        const double z_next_real = z_real*z_real - z_imaginary*z_imaginary + c_real; 
        const double z_next_imaginary = 2*z_real*z_imaginary + c_imaginary;
        z_real = z_next_real;
        z_imaginary = z_next_imaginary;

        // if at any point |z| > 2 then z is **not** in the mandelbrot set
        // where |z| is the complex magnitude of z

        double z_magnitude2 = z_real*z_real + z_imaginary*z_imaginary;
        if (z_magnitude2 > 4.0)
        {
            const float grey_scale = (float)n / (float)(iterations-1);
            return find_colour(grey_scale);
        }
        
    }
    return find_colour(1.0f);
}

static inline coord_t pixel_to_complex(int pixel_x, int pixel_y, const screen_t* screen)
{
    coord_t coordinates;

    const double normalised_x = (double)pixel_x / (double)screen->screen_width;
    const double normalised_y = (double)pixel_y / (double)screen->screen_height;

    const double complex_real = normalised_x * screen->complex_width;
    const double complex_imag = normalised_y * screen->complex_height;

    coordinates.real = complex_real - screen->complex_width / 2.0 + screen->complex_centre_real;
    coordinates.imag = complex_imag - screen->complex_height / 2.0 + screen->complex_centre_imag;

    return coordinates;
}

static inline colour_t find_colour(float grey_scale)
{
    colour_t colour;

    const float sina = sinf( 2.0f * PI * grey_scale );
    const float sinb = sinf( 10.0f * PI * grey_scale );

    colour.red      = 255.0f * (grey_scale - 1.0f) * sinf(grey_scale * 30.0f);
    colour.green    = 255.0f * (1.0f - grey_scale) * logf(grey_scale + 1.0f);
    colour.blue     = 255.0f * (1.0f - grey_scale) * cosf(grey_scale * 2.0f);
    return colour;

}