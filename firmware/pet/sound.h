/* sound.h - buzzer tunes. Owner: Person B
   5 V passive buzzer. Pin is in docs/wiring-input.md.
   The tunes play in their own background task, so they sound AT THE SAME TIME as the
   LCD animation (play_eat / play_ball wait until they are finished). */
#pragma once
#include <Arduino.h>

#define PIN_BUZZER 13

#define SOUND_EAT    1
#define SOUND_PLAY   2
#define SOUND_HUNGRY 3
#define SOUND_BEEP   4     /* short click, used by input_test */

/* Set the buzzer up and start the sound task. Call once from setup(). */
void sound_begin();

/* Start a tune and return at once. A new tune replaces one that is still playing. */
void sound_play(int tune);
