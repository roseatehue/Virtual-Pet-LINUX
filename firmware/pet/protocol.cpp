/* protocol.cpp - sending BTN: lines and reading STAT: / ANIM: lines. Owner: Person B */
#include "protocol.h"
#include <stdio.h>
#include <string.h>
#include "input.h"

#define LINE_MAX 64

static char line[LINE_MAX];
static int  line_len = 0;

void protocol_begin() {
  Serial.begin(115200);
}

void protocol_send_button(int button) {
  if (button == BTN_FEED)      Serial.print("BTN:FEED\n");
  else if (button == BTN_PLAY) Serial.print("BTN:PLAY\n");
}

/* Turn one finished line into a message. Returns false for anything we do not know
   (for example the ESP32's own boot text), so it is ignored. */
static bool parse_line(const char *s, ProtoMsg *msg) {
  if (strcmp(s, "ANIM:EAT") == 0)  { msg->type = MSG_ANIM_EAT;  return true; }
  if (strcmp(s, "ANIM:PLAY") == 0) { msg->type = MSG_ANIM_PLAY; return true; }
  if (strncmp(s, "STAT:", 5) == 0) {
    int h, f, hp;
    char extra;
    if (sscanf(s + 5, "%d,%d,%d%c", &h, &f, &hp, &extra) == 3) {   /* exactly three numbers */
      msg->type = MSG_STAT;
      msg->hunger = constrain(h, 0, 100);
      msg->happiness = constrain(f, 0, 100);
      msg->health = constrain(hp, 0, 100);
      return true;
    }
  }
  return false;
}

bool protocol_poll(ProtoMsg *msg) {
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == '\r') continue;                         /* ignore CR of CRLF */
    if (c == '\n') {
      line[line_len] = 0;
      line_len = 0;
      if (parse_line(line, msg)) return true;        /* leave the rest of the bytes for next call */
      continue;
    }
    if (line_len < LINE_MAX - 1) line[line_len++] = c;
    else line_len = 0;                               /* too long: throw it away */
  }
  return false;
}
