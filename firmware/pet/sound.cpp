/* sound.cpp - buzzer tunes. Owner: Person B
   A passive buzzer makes a tone when we drive it with a square wave of the right
   frequency. The ESP32 "ledc" hardware makes that wave, so the CPU is free. */
#include "sound.h"

/* arduino-esp32 version 3 changed the ledc functions, so support both. */
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  #define BUZZER_START()   ledcAttach(PIN_BUZZER, 2000, 10)
  #define BUZZER_TONE(f)   ledcWriteTone(PIN_BUZZER, (f))
#else
  #define BUZZER_CHANNEL 0
  #define BUZZER_START()   do { ledcSetup(BUZZER_CHANNEL, 2000, 10); ledcAttachPin(PIN_BUZZER, BUZZER_CHANNEL); } while (0)
  #define BUZZER_TONE(f)   ledcWriteTone(BUZZER_CHANNEL, (f))
#endif

/* Notes: frequency in Hz, then length in ms. Frequency 0 = silence. */
struct Note { uint16_t hz; uint16_t ms; };

static const Note tune_eat[]    = { {880, 90}, {0, 30}, {880, 90}, {0, 30}, {988, 90}, {0, 30}, {1175, 160} };
static const Note tune_play[]   = { {523, 100}, {659, 100}, {784, 100}, {1047, 100}, {784, 100}, {1047, 200} };
static const Note tune_hungry[] = { {440, 200}, {0, 80}, {392, 200}, {0, 80}, {330, 350} };
static const Note tune_beep[]   = { {1500, 60} };

static volatile int requested = 0;      /* written by loop(), read by the sound task */

static void play_notes(const Note *notes, int count) {
  for (int i = 0; i < count; i++) {
    if (requested != 0) { BUZZER_TONE(0); return; }      /* a new tune was asked for: stop this one */
    BUZZER_TONE(notes[i].hz);
    vTaskDelay(pdMS_TO_TICKS(notes[i].ms));
  }
  BUZZER_TONE(0);
}

#define COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))

static void sound_task(void *arg) {
  (void)arg;
  for (;;) {
    int tune = requested;
    if (tune == 0) { vTaskDelay(pdMS_TO_TICKS(10)); continue; }
    requested = 0;                                      /* we took the request */
    switch (tune) {
      case SOUND_EAT:    play_notes(tune_eat, COUNT(tune_eat)); break;
      case SOUND_PLAY:   play_notes(tune_play, COUNT(tune_play)); break;
      case SOUND_HUNGRY: play_notes(tune_hungry, COUNT(tune_hungry)); break;
      case SOUND_BEEP:   play_notes(tune_beep, COUNT(tune_beep)); break;
    }
  }
}

void sound_begin() {
  BUZZER_START();
  BUZZER_TONE(0);
  xTaskCreate(sound_task, "sound", 2048, NULL, 1, NULL);
}

void sound_play(int tune) {
  requested = tune;
}
