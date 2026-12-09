/* input_test.ino - smallest button + buzzer test. Owner: Person B
   Open the serial monitor at 115200. Each REAL press prints ONE line (no double counts)
   and gives one short beep. Pins match firmware/pet/input.h and sound.h.
   Wiring: docs/wiring-input.md */

#define PIN_BTN_FEED  25
#define PIN_BTN_PLAY  26
#define PIN_BTN_EXTRA 27
#define PIN_BUZZER    13
#define DEBOUNCE_MS   30

const uint8_t pins[3] = { PIN_BTN_FEED, PIN_BTN_PLAY, PIN_BTN_EXTRA };
const char *names[3]  = { "FEED", "PLAY", "EXTRA" };
bool stable_down[3], last_raw[3];
unsigned long changed_at[3];
unsigned long count[3];

void beep(int hz, int ms) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWriteTone(PIN_BUZZER, hz); delay(ms); ledcWriteTone(PIN_BUZZER, 0);
#else
  ledcWriteTone(0, hz); delay(ms); ledcWriteTone(0, 0);
#endif
}

void setup() {
  Serial.begin(115200);
  for (int i = 0; i < 3; i++) pinMode(pins[i], INPUT_PULLUP);
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(PIN_BUZZER, 2000, 10);
#else
  ledcSetup(0, 2000, 10); ledcAttachPin(PIN_BUZZER, 0);
#endif
  Serial.println("input_test started: press the buttons");
  beep(1000, 100);
}

void loop() {
  unsigned long now = millis();
  for (int i = 0; i < 3; i++) {
    bool raw = (digitalRead(pins[i]) == LOW);
    if (raw != last_raw[i]) { last_raw[i] = raw; changed_at[i] = now; }
    else if (raw != stable_down[i] && now - changed_at[i] >= DEBOUNCE_MS) {
      stable_down[i] = raw;
      if (raw) {
        count[i]++;
        Serial.print(names[i]); Serial.print(" pressed, count = "); Serial.println(count[i]);
        beep(1500, 60);
      }
    }
  }
}
