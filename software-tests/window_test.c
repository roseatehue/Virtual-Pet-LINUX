// Window test: shows the pet on a pretend 128x160 LCD. No hardware needed.
// Build: gcc -Wall -I. -I../firmware/pet -o window_test window_test.c $(sdl2-config --cflags --libs)
// Run:   ./window_test      (close the window or press Esc to quit)
#include <stdio.h>
#include <SDL2/SDL.h>
#include "chick.h"
#include "icecream.h"
#include "burger.h"
#include "ball.h"

#define SCREEN_W 128
#define SCREEN_H 160
#define SCALE 4            // each LCD pixel is drawn as 4x4 so it is easy to see
#define KEY_COLOR 0xF81F   // this value in a sprite means "transparent"
#define STEP_MS 250        // time between walking steps
#define STEP_PX 4          // pixels moved per step

static SDL_Surface *screen;

// Turn one RGB565 pixel (what the LCD uses) into a color SDL understands.
static Uint32 color565(uint16_t v) {
    Uint8 r = ((v >> 11) & 31) * 255 / 31;
    Uint8 g = ((v >> 5) & 63) * 255 / 63;
    Uint8 b = (v & 31) * 255 / 31;
    return SDL_MapRGB(screen->format, r, g, b);
}

// Draw a sprite at (x, y), skipping transparent pixels.
static void draw_sprite(const uint16_t *img, int w, int h, int x, int y) {
    for (int j = 0; j < h; j++) {
        for (int i = 0; i < w; i++) {
            uint16_t v = img[j * w + i];
            if (v == KEY_COLOR) continue;
            int px = x + i, py = y + j;
            if (px < 0 || px >= SCREEN_W || py < 0 || py >= SCREEN_H) continue;
            SDL_Rect r = {px * SCALE, py * SCALE, SCALE, SCALE};
            SDL_FillRect(screen, &r, color565(v));
        }
    }
}

int main(void) {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL error: %s\n", SDL_GetError());
        return 1;
    }
    SDL_Window *win = SDL_CreateWindow("Pet LCD test (128x160)", SDL_WINDOWPOS_CENTERED,
                                       SDL_WINDOWPOS_CENTERED, SCREEN_W * SCALE,
                                       SCREEN_H * SCALE, 0);
    if (!win) {
        fprintf(stderr, "SDL error: %s\n", SDL_GetError());
        return 1;
    }
    screen = SDL_GetWindowSurface(win);
    Uint32 background = SDL_MapRGB(screen->format, 230, 220, 250);  // soft lavender

    int x = 44, dir = 1;
    Uint32 last_step = 0;
    int running = 1;
#ifdef SHOT
    int frames = 0;
#endif
    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = 0;
            if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE) running = 0;
        }

        // Walk left and right, turn around at the screen edges.
        Uint32 now = SDL_GetTicks();
        if (now - last_step >= STEP_MS) {
            last_step = now;
            x += dir * STEP_PX;
            if (x <= 0) { x = 0; dir = 1; }
            if (x + CHICK_W >= SCREEN_W) { x = SCREEN_W - CHICK_W; dir = -1; }
        }

        SDL_FillRect(screen, NULL, background);
        draw_sprite(chick, CHICK_W, CHICK_H, x, 30);
        draw_sprite(icecream, ICECREAM_W, ICECREAM_H, 4, 100);
        draw_sprite(burger, BURGER_W, BURGER_H, 44, 100);
        draw_sprite(ball, BALL_W, BALL_H, 84, 100);
        SDL_UpdateWindowSurface(win);
        SDL_Delay(20);
#ifdef SHOT
        if (++frames == 30) {
            SDL_SaveBMP(screen, "shot.bmp");
            running = 0;
        }
#endif
    }
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
