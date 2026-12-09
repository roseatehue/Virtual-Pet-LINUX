/* protocol.h - the text messages between ESP32 and Linux. Owner: Person B
   One message per line, each line ends with a newline, 115200 baud, stats are 0-100.
     ESP32 -> Linux:  BTN:FEED   BTN:PLAY
     Linux -> ESP32:  STAT:hunger,happiness,health   ANIM:EAT   ANIM:PLAY
   Serial.print() is not used for debug text: the same cable carries the protocol. */
#pragma once
#include <Arduino.h>

#define MSG_NONE      0
#define MSG_STAT      1
#define MSG_ANIM_EAT  2
#define MSG_ANIM_PLAY 3

typedef struct {
  int type;                       /* MSG_... */
  int hunger, happiness, health;  /* only set when type == MSG_STAT */
} ProtoMsg;

/* Start the serial port (115200). Call once from setup(). */
void protocol_begin();

/* Send BTN:FEED or BTN:PLAY. `button` is BTN_FEED or BTN_PLAY from input.h. */
void protocol_send_button(int button);

/* Call often from loop(). Reads whatever bytes have arrived. Returns true and fills *msg
   when one complete, valid line was received; otherwise false. Never waits. */
bool protocol_poll(ProtoMsg *msg);
