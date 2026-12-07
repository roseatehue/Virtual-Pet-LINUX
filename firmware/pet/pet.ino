/* pet.ino - ESP32 sketch. Owners: Person A + Person B together.
   THIS VERSION IS A DISPLAY DEMO (Person A): it shows the chick walking and runs
   both animations by itself. Person B adds the serial/button/sound code later;
   the demo part in loop() is then replaced by reading STAT:/ANIM: lines. */
#include "display.h"

void setup() {
  Serial.begin(115200);
  display_begin();
  display_show_stats(70, 70, 70);
}

void loop() {
  display_update();                 /* chick walks */

  static unsigned long last_demo = 0;
  static int step = 0;
  if (millis() - last_demo >= 6000) {
    last_demo = millis();
    switch (step % 4) {
      case 0: play_eat(FOOD_ICECREAM); display_show_stats(85, 70, 70); break;
      case 1: play_ball();             display_show_stats(85, 85, 70); break;
      case 2: play_eat(FOOD_BURGER);   display_show_stats(100, 85, 70); break;
      case 3: display_show_stats(20, 40, 60); break;   /* shows the orange and red colours */
    }
    step++;
  }
}
