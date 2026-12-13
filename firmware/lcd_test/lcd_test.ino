/* lcd_test.ino - smallest LCD test. Owner: Person A
   Fills the 1.8" ST7735S screen with red, green, blue, then white, 1 second each, forever.
   Pins are in docs/wiring-lcd.md. Tested on the real board: all four colours show correctly. */
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <SPI.h>

#define TFT_CS   5
#define TFT_DC   16
#define TFT_RST  17
/* SPI clock = GPIO 18 and data (MOSI) = GPIO 23 are the ESP32's default SPI pins */

Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);

void setup() {
  Serial.begin(115200);
  tft.initR(INITR_BLACKTAB);   /* if the picture is shifted or has a stripe, try INITR_GREENTAB or INITR_REDTAB */
  tft.setRotation(0);          /* 0 = portrait, 128 wide x 160 tall */
  Serial.println("lcd_test started");
}

void loop() {
  tft.fillScreen(ST77XX_RED);   Serial.println("RED");   delay(1000);
  tft.fillScreen(ST77XX_GREEN); Serial.println("GREEN"); delay(1000);
  tft.fillScreen(ST77XX_BLUE);  Serial.println("BLUE");  delay(1000);
  tft.fillScreen(ST77XX_WHITE); Serial.println("WHITE"); delay(1000);
}
