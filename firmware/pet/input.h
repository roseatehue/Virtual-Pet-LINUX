/* input.h - the push buttons (with debounce). Owner: Person B
   Pins are in docs/wiring-input.md. Each button connects its pin to GND when pressed
   (the ESP32's built-in pull-up resistor keeps the pin HIGH when not pressed). */
#pragma once
#include <Arduino.h>

/* GPIO numbers. Not used by the LCD (5, 16, 17, 18, 23). Change them here AND in
   docs/wiring-input.md if you wire the buttons differently. */
#define PIN_BTN_FEED  25
#define PIN_BTN_PLAY  26
#define PIN_BTN_EXTRA 27     /* third button on the breadboard, not used by the protocol yet */

#define BTN_NONE  0
#define BTN_FEED  1
#define BTN_PLAY  2
#define BTN_EXTRA 3

/* Set the button pins up. Call once from setup(). */
void input_begin();

/* Call often from loop(). Returns BTN_FEED / BTN_PLAY / BTN_EXTRA ONCE for each real
   press (switch bounce and holding the button down do not repeat it), else BTN_NONE.
   Returns at once (does not wait). */
int input_poll();
