/* input.cpp - button reading without bounce errors. Owner: Person B
   A mechanical button does not switch cleanly: for a few milliseconds the contact
   flickers on/off ("bounce"). One press would look like many. Fix: a new reading must
   stay the same for DEBOUNCE_MS before we believe it. */
#include "input.h"

#define NUM_BUTTONS 3
#define DEBOUNCE_MS 30

static const uint8_t pins[NUM_BUTTONS]  = { PIN_BTN_FEED, PIN_BTN_PLAY, PIN_BTN_EXTRA };
static const int     codes[NUM_BUTTONS] = { BTN_FEED, BTN_PLAY, BTN_EXTRA };

static bool          stable_down[NUM_BUTTONS];   /* what we believe: true = pressed */
static bool          last_raw[NUM_BUTTONS];      /* last raw reading */
static unsigned long raw_changed_at[NUM_BUTTONS];

void input_begin() {
  for (int i = 0; i < NUM_BUTTONS; i++) {
    pinMode(pins[i], INPUT_PULLUP);
    stable_down[i] = false;
    last_raw[i] = false;
    raw_changed_at[i] = millis();
  }
}

int input_poll() {
  unsigned long now = millis();
  int event = BTN_NONE;
  for (int i = 0; i < NUM_BUTTONS; i++) {
    bool raw = (digitalRead(pins[i]) == LOW);        /* LOW = pressed */
    if (raw != last_raw[i]) {                        /* reading changed: restart the timer */
      last_raw[i] = raw;
      raw_changed_at[i] = now;
    } else if (raw != stable_down[i] && now - raw_changed_at[i] >= DEBOUNCE_MS) {
      stable_down[i] = raw;                          /* the new state lasted long enough */
      if (raw && event == BTN_NONE) event = codes[i];   /* report the press, not the release */
    }
  }
  return event;
}
