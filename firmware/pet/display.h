/* display.h - LCD drawing for the virtual pet. Owner: Person A
   Screen: 1.8" ST7735S, 128x160, portrait. Pins are in docs/wiring-lcd.md.
   Called from pet.ino (A + B together). */
#pragma once
#include <Arduino.h>

#define FOOD_ICECREAM 0
#define FOOD_BURGER   1

/* Start the LCD and draw the empty pet screen. Call once from setup(). */
void display_begin();

/* Call often from loop(). Every 250 ms the chick takes one step left or right
   and turns around at the screen edges. Returns at once (does not wait). */
void display_update();

/* Redraw the three stat bars (Food = hunger, Fun = happiness, Health).
   Values are 0-100; anything outside is clamped. Call when a STAT: line arrives. */
void display_show_stats(int hunger, int happiness, int health);

/* Eating animation (about 1.5 s, waits until finished). Call when ANIM:EAT arrives.
   food = FOOD_ICECREAM or FOOD_BURGER. */
void play_eat(int food);

/* Ball animation (about 1.2 s, waits until finished). Call when ANIM:PLAY arrives. */
void play_ball();
