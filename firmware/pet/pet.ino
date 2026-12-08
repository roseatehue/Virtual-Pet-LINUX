/* pet.ino - ESP32 sketch: the pet's body. Owners: Person A (display) + Person B (input, sound, serial).
   The ESP32 keeps NO stats. It shows what Linux sends (STAT:) and tells Linux about
   button presses (BTN:). Nothing else may be printed on Serial (see protocol.h). */
#include "display.h"
#include "input.h"
#include "sound.h"
#include "protocol.h"

#define HUNGRY_BELOW 25            /* hungry warning when hunger falls below this */

static int last_hunger = 100;
static int next_food = FOOD_ICECREAM;

void setup() {
  display_begin();
  display_show_stats(70, 70, 70);  /* shown until the first STAT: line arrives */
  input_begin();
  sound_begin();
  protocol_begin();
}

void loop() {
  display_update();                /* the chick walks (returns at once) */

  /* 1. button pressed -> tell Linux. Linux decides what happens. */
  int button = input_poll();
  if (button == BTN_FEED || button == BTN_PLAY) protocol_send_button(button);

  /* 2. message from Linux -> show it */
  ProtoMsg msg;
  while (protocol_poll(&msg)) {
    switch (msg.type) {
      case MSG_STAT:
        display_show_stats(msg.hunger, msg.happiness, msg.health);
        if (msg.hunger < HUNGRY_BELOW && last_hunger >= HUNGRY_BELOW) sound_play(SOUND_HUNGRY);
        last_hunger = msg.hunger;
        break;
      case MSG_ANIM_EAT:
        sound_play(SOUND_EAT);                      /* sound runs in the background ... */
        play_eat(next_food);                        /* ... while the animation plays (waits ~1.5 s) */
        next_food = (next_food == FOOD_ICECREAM) ? FOOD_BURGER : FOOD_ICECREAM;
        break;
      case MSG_ANIM_PLAY:
        sound_play(SOUND_PLAY);
        play_ball();
        break;
    }
  }
}
