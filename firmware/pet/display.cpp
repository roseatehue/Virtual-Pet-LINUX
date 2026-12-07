/* display.cpp - LCD drawing for the virtual pet. Owner: Person A
   Layout (128 x 160):  y 0-43   stat bars (drawn straight to the LCD)
                        y 44-159 scene: chick, food, ball
   The scene is drawn into a memory copy first and sent to the LCD in one go,
   so the picture does not flicker. Sprites: 40x40, RGB565, 0xF81F = transparent. */
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <SPI.h>
#include "display.h"
#include "chick.h"
#include "icecream.h"
#include "burger.h"
#include "ball.h"

/* LCD pins (see docs/wiring-lcd.md). Clock = GPIO 18, data = GPIO 23 (ESP32 default SPI). */
#define TFT_CS   5
#define TFT_DC   16
#define TFT_RST  17

#define SCREEN_W   128
#define SCREEN_H   160
#define PANEL_H    44                     /* stat bar area at the top */
#define SCENE_Y    PANEL_H
#define SCENE_H    (SCREEN_H - PANEL_H)   /* 116 */
#define SPRITE     40                     /* all sprites are 40x40 */
#define KEY_COLOR  0xF81F                 /* transparent */

#define STEP_MS    250                    /* time between walking steps */
#define STEP_PX    4                      /* pixels per step */
#define CHICK_Y    20                     /* top of the chick inside the scene */
#define ITEM_Y     66                     /* top of food / ball inside the scene */

static Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);
static GFXcanvas16 *scene = nullptr;
static uint16_t bg;                       /* background colour, set in display_begin */

static int chick_x = 44;
static int chick_dir = 1;
static unsigned long last_step = 0;

static int stat_food = 70, stat_fun = 70, stat_health = 70;

/* ---------- scene ---------- */

/* Draw one sprite into the scene copy, skipping transparent pixels.
   Parts outside the scene are cut off by the canvas. */
static void draw_sprite(const uint16_t *img, int x, int y) {
  for (int j = 0; j < SPRITE; j++) {
    for (int i = 0; i < SPRITE; i++) {
      uint16_t c = pgm_read_word(&img[j * SPRITE + i]);
      if (c != KEY_COLOR) scene->drawPixel(x + i, y + j, c);
    }
  }
}

/* Draw the whole scene and send it to the LCD.
   cy = chick top, item = food/ball sprite or NULL, (ix, iy) = its position. */
static void render(int cy, const uint16_t *item, int ix, int iy) {
  if (scene == nullptr) return;
  scene->fillScreen(bg);
  draw_sprite(chick, chick_x, cy);
  if (item != nullptr) draw_sprite(item, ix, iy);
  tft.drawRGBBitmap(0, SCENE_Y, scene->getBuffer(), SCREEN_W, SCENE_H);
}

/* ---------- stat bars ---------- */

static int clamp100(int v) { return v < 0 ? 0 : (v > 100 ? 100 : v); }

static uint16_t bar_colour(int v) {
  if (v >= 50) return ST77XX_GREEN;
  if (v >= 25) return ST77XX_ORANGE;
  return ST77XX_RED;
}

static void draw_bar(int row, const char *label, int v) {
  const int y = 4 + row * 14, bx = 42, bw = 82, bh = 10;
  tft.fillRect(0, y, SCREEN_W, bh + 2, bg);
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_BLACK);
  tft.setCursor(2, y + 2);
  tft.print(label);
  tft.drawRect(bx, y, bw, bh, ST77XX_BLACK);
  tft.fillRect(bx + 1, y + 1, (bw - 2) * v / 100, bh - 2, bar_colour(v));
}

void display_show_stats(int hunger, int happiness, int health) {
  stat_food = clamp100(hunger);
  stat_fun = clamp100(happiness);
  stat_health = clamp100(health);
  draw_bar(0, "Food", stat_food);
  draw_bar(1, "Fun", stat_fun);
  draw_bar(2, "Health", stat_health);
}

/* ---------- public functions ---------- */

void display_begin() {
  tft.initR(INITR_BLACKTAB);   /* the setting that worked in lcd_test.ino */
  tft.setRotation(0);          /* portrait, 128 wide x 160 tall */
  bg = tft.color565(230, 220, 250);   /* soft lavender, same as window_test */
  tft.fillScreen(bg);

  scene = new GFXcanvas16(SCREEN_W, SCENE_H);   /* about 29 KB of RAM */
  if (scene == nullptr || scene->getBuffer() == nullptr) {
    Serial.println("display: out of memory for the scene");
    scene = nullptr;
    return;
  }
  display_show_stats(stat_food, stat_fun, stat_health);
  render(CHICK_Y, NULL, 0, 0);
  last_step = millis();
}

void display_update() {
  unsigned long now = millis();
  if (now - last_step < STEP_MS) return;
  last_step = now;

  chick_x += chick_dir * STEP_PX;
  if (chick_x <= 0) { chick_x = 0; chick_dir = 1; }
  if (chick_x + SPRITE >= SCREEN_W) { chick_x = SCREEN_W - SPRITE; chick_dir = -1; }
  render(CHICK_Y, NULL, 0, 0);
}

/* Which side of the chick has more room: food and ball come from there. */
static bool room_on_right() { return chick_x + SPRITE / 2 < SCREEN_W / 2; }

static int clamp_x(int x) { return x < 0 ? 0 : (x > SCREEN_W - SPRITE ? SCREEN_W - SPRITE : x); }

void play_eat(int food) {
  const uint16_t *item = (food == FOOD_BURGER) ? burger : icecream;
  bool right = room_on_right();
  int from = clamp_x(right ? chick_x + SPRITE + 6 : chick_x - SPRITE - 6);
  int to   = clamp_x(right ? chick_x + SPRITE - 12 : chick_x - SPRITE + 12);

  /* 1. the food slides to the chick's mouth */
  for (int s = 0; s <= 5; s++) {
    render(CHICK_Y, item, from + (to - from) * s / 5, CHICK_Y + 10);
    delay(120);
  }
  /* 2. the food is gone and the chick hops with joy */
  for (int hop = 0; hop < 3; hop++) {
    render(CHICK_Y - 8, NULL, 0, 0);
    delay(120);
    render(CHICK_Y, NULL, 0, 0);
    delay(120);
  }
  last_step = millis();
}

void play_ball() {
  static const int up[12] = {0, 12, 20, 24, 20, 12, 0, 12, 20, 24, 20, 12};   /* two bounces */
  bool right = room_on_right();
  int bx = clamp_x(right ? chick_x + SPRITE + 4 : chick_x - SPRITE - 4);

  for (int t = 0; t < 12; t++) {
    render(CHICK_Y - up[t] / 4, ball, bx, ITEM_Y - up[t]);   /* chick hops a little too */
    delay(100);
  }
  render(CHICK_Y, NULL, 0, 0);
  last_step = millis();
}
