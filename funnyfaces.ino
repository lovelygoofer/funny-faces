/*
  Cute faces controlled from your PC over USB serial.
  Works on Arduino Uno/Nano AND ESP32 (auto-detected).

  The PC script (knob_faces.py) sends single characters:
    '+'  -> one face happier
    '-'  -> one face sadder
    '0'  -> back to the normal face

  The mood dial has 15 faces, from angry to surprised.

  Libraries: Adafruit SSD1306, Adafruit GFX Library

  OLED wiring:
    Uno:    GND->GND, VDD->5V,  SCK->A5,      SDA->A4
    ESP32:  GND->GND, VDD->3V3, SCK->GPIO 22, SDA->GPIO 21
*/

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_W 128
#define SCREEN_H 64          // change to 32 if you have a 128x32 screen
#define OLED_ADDR 0x3C       // try 0x3D if the display isn't found

Adafruit_SSD1306 oled(SCREEN_W, SCREEN_H, &Wire, -1);

enum Face {
  NORMAL, BLINK, ANGRY, CRYING, SAD, WORRIED, SLEEPY, BORED,
  CONTENT, HAPPY, WINK, TONGUE, HEARTS, STARRY, LAUGH, SURPRISED
};

// The mood dial, from darkest to brightest. Reorder or remove faces as you like.
const Face MOODS[] = {
  ANGRY, CRYING, SAD, WORRIED, SLEEPY, BORED,
  NORMAL,
  CONTENT, HAPPY, WINK, TONGUE, HEARTS, STARRY, LAUGH, SURPRISED
};
const int NUM_MOODS = sizeof(MOODS) / sizeof(MOODS[0]);
const int START_MOOD = 6;    // index of NORMAL in the list above

// ---------- drawing helpers ----------

// Mouth/eye curve. smile=true -> corners up (smile), false -> corners down (frown)
void mouth(Adafruit_SSD1306 &d, int cx, int cy, int w, int depth, bool smile) {
  for (int dx = -w; dx <= w; dx++) {
    int y = (long)depth * dx * dx / ((long)w * w);
    if (smile) y = -y;
    d.fillRect(cx + dx, cy + y, 1, 3, SSD1306_WHITE);
  }
}

void thickLine(Adafruit_SSD1306 &d, int x0, int y0, int x1, int y1, int t) {
  for (int o = 0; o < t; o++)
    d.drawLine(x0, y0 + o - t / 2, x1, y1 + o - t / 2, SSD1306_WHITE);
}

// Open mouth: bottom half of a disc, flat on top
void halfMouth(Adafruit_SSD1306 &d, int cx, int cy, int r) {
  d.fillCircle(cx, cy, r, SSD1306_WHITE);
  d.fillRect(cx - r - 1, cy - r - 1, 2 * r + 3, r + 1, SSD1306_BLACK);
}

// "^" shaped joyful closed eye
void happyEye(Adafruit_SSD1306 &d, int cx, int cy) {
  for (int t = -1; t <= 1; t++) {
    d.drawLine(cx - 10, cy + 8 + t, cx, cy - 2 + t, SSD1306_WHITE);
    d.drawLine(cx, cy - 2 + t, cx + 10, cy + 8 + t, SSD1306_WHITE);
  }
}

void heart(Adafruit_SSD1306 &d, int cx, int cy, int s) {
  d.fillCircle(cx - s / 2, cy - s / 4, s / 2, SSD1306_WHITE);
  d.fillCircle(cx + s / 2, cy - s / 4, s / 2, SSD1306_WHITE);
  d.fillTriangle(cx - s, cy - s / 8, cx + s, cy - s / 8, cx, cy + s, SSD1306_WHITE);
}

// 4-point sparkle star; w = half-width of the star's waist
void sparkle(Adafruit_SSD1306 &d, int cx, int cy, int r, int w) {
  d.fillTriangle(cx, cy - r, cx - w, cy, cx + w, cy, SSD1306_WHITE);
  d.fillTriangle(cx, cy + r, cx - w, cy, cx + w, cy, SSD1306_WHITE);
  d.fillTriangle(cx - r, cy, cx, cy - w, cx, cy + w, SSD1306_WHITE);
  d.fillTriangle(cx + r, cy, cx, cy - w, cx, cy + w, SSD1306_WHITE);
}

void blush(Adafruit_SSD1306 &d, int cx, int cy) {
  for (int i = 0; i < 3; i++)
    d.drawLine(cx + i * 4, cy + 5, cx + i * 4 + 3, cy, SSD1306_WHITE);
}

void tear(Adafruit_SSD1306 &d, int cx, int cy) {
  d.fillCircle(cx, cy, 3, SSD1306_WHITE);
  d.fillTriangle(cx - 3, cy - 1, cx + 3, cy - 1, cx, cy - 7, SSD1306_WHITE);
}

void roundEyes(Adafruit_SSD1306 &d, int h) {
  d.fillRoundRect(28, 32 - h / 2 - 6, 20, h, 6, SSD1306_WHITE);
  d.fillRoundRect(80, 32 - h / 2 - 6, 20, h, 6, SSD1306_WHITE);
}

// ---------- faces ----------

void drawFace(Adafruit_SSD1306 &d, Face f) {
  d.clearDisplay();
  switch (f) {
    case NORMAL:
      roundEyes(d, 26);
      mouth(d, 64, 48, 16, 6, true);
      break;

    case BLINK:
      roundEyes(d, 3);
      mouth(d, 64, 48, 16, 6, true);
      break;

    case ANGRY:
      roundEyes(d, 22);
      d.fillTriangle(27, 13, 49, 13, 49, 30, SSD1306_BLACK);   // slanted lids
      d.fillTriangle(79, 13, 101, 13, 79, 30, SSD1306_BLACK);
      thickLine(d, 26, 11, 50, 24, 3);                          // brows
      thickLine(d, 78, 24, 102, 11, 3);
      mouth(d, 64, 54, 14, 6, false);
      break;

    case CRYING:
      mouth(d, 38, 24, 10, 5, false);                           // squeezed eyes
      mouth(d, 90, 24, 10, 5, false);
      for (int y = 34; y < 62; y += 9) {                        // streaming tears
        d.fillRect(36, y, 3, 6, SSD1306_WHITE);
        d.fillRect(89, y, 3, 6, SSD1306_WHITE);
      }
      d.drawRoundRect(54, 44, 20, 14, 6, SSD1306_WHITE);        // wailing mouth
      break;

    case SAD:
      roundEyes(d, 24);
      d.fillTriangle(26, 12, 50, 12, 26, 30, SSD1306_BLACK);    // droopy outer lids
      d.fillTriangle(78, 12, 102, 12, 102, 30, SSD1306_BLACK);
      mouth(d, 64, 52, 14, 6, false);
      tear(d, 92, 46);
      break;

    case WORRIED:
      roundEyes(d, 22);
      thickLine(d, 26, 12, 50, 5, 3);                           // brows raised in the middle
      thickLine(d, 78, 5, 102, 12, 3);
      thickLine(d, 50, 50, 57, 46, 2);                          // wobbly mouth
      thickLine(d, 57, 46, 64, 50, 2);
      thickLine(d, 64, 50, 71, 46, 2);
      thickLine(d, 71, 46, 78, 50, 2);
      tear(d, 112, 24);                                         // sweat drop
      break;

    case SLEEPY:
      for (int t = 0; t < 3; t++) {
        d.drawLine(26, 26 + t, 48, 26 + t, SSD1306_WHITE);
        d.drawLine(80, 26 + t, 102, 26 + t, SSD1306_WHITE);
      }
      d.drawCircle(64, 50, 4, SSD1306_WHITE);
      d.setTextColor(SSD1306_WHITE);
      d.setTextSize(2); d.setCursor(100, 2); d.print('z');
      d.setTextSize(1); d.setCursor(114, 0); d.print('z');
      break;

    case BORED:
      roundEyes(d, 26);
      d.fillRect(26, 12, 26, 14, SSD1306_BLACK);                // half-closed lids
      d.fillRect(78, 12, 26, 14, SSD1306_BLACK);
      d.fillRect(54, 50, 20, 3, SSD1306_WHITE);                 // flat mouth
      break;

    case CONTENT:
      mouth(d, 38, 28, 10, 5, true);                            // peaceful closed eyes
      mouth(d, 90, 28, 10, 5, true);
      mouth(d, 64, 46, 14, 6, true);
      blush(d, 12, 38);
      blush(d, 104, 38);
      break;

    case HAPPY:
      halfMouth(d, 64, 42, 13);
      happyEye(d, 38, 24);
      happyEye(d, 90, 24);
      blush(d, 12, 38);
      blush(d, 104, 38);
      break;

    case WINK:
      roundEyes(d, 26);
      d.fillRect(76, 10, 28, 32, SSD1306_BLACK);                // erase right eye
      happyEye(d, 90, 26);
      mouth(d, 64, 48, 18, 7, true);
      break;

    case TONGUE:
      roundEyes(d, 26);
      mouth(d, 64, 44, 14, 7, true);
      d.fillRoundRect(68, 45, 12, 13, 5, SSD1306_WHITE);        // tongue
      d.drawFastVLine(74, 49, 5, SSD1306_BLACK);
      break;

    case HEARTS:
      heart(d, 38, 24, 14);
      heart(d, 90, 24, 14);
      mouth(d, 64, 46, 14, 6, true);
      blush(d, 12, 38);
      blush(d, 104, 38);
      break;

    case STARRY:
      halfMouth(d, 64, 44, 10);
      sparkle(d, 38, 24, 13, 3);
      sparkle(d, 90, 24, 13, 3);
      sparkle(d, 14, 10, 5, 1);
      sparkle(d, 114, 52, 5, 1);
      break;

    case LAUGH:
      halfMouth(d, 64, 40, 17);
      happyEye(d, 38, 22);
      happyEye(d, 90, 22);
      tear(d, 14, 36);                                          // tears of joy
      tear(d, 114, 36);
      break;

    case SURPRISED:
      d.drawCircle(38, 24, 13, SSD1306_WHITE);
      d.drawCircle(90, 24, 13, SSD1306_WHITE);
      d.fillCircle(38, 24, 5, SSD1306_WHITE);
      d.fillCircle(90, 24, 5, SSD1306_WHITE);
      d.drawCircle(64, 50, 6, SSD1306_WHITE);
      d.drawCircle(64, 50, 5, SSD1306_WHITE);
      break;
  }
  d.display();
}

// ---------- state ----------

int mood = START_MOOD;
bool blinking = false;
unsigned long nextBlink = 0;
unsigned long blinkEnd = 0;

void showMood() {
  blinking = false;
  nextBlink = millis() + random(2500, 5000);
  drawFace(oled, MOODS[mood]);
}

// ---------- setup / loop ----------

void setup() {
  Serial.begin(115200);
#if defined(ESP32)
  Wire.begin(21, 22);
#else
  Wire.begin();
#endif

  if (!oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println(F("Display not found! Check wiring / address."));
    while (true) delay(1000);
  }

#if defined(ESP32)
  randomSeed(esp_random());
#else
  randomSeed(analogRead(A0));
#endif

  showMood();
}

void loop() {
  // Commands from the PC
  while (Serial.available()) {
    char c = Serial.read();
    int newMood = mood;
    if (c == '+')      newMood = constrain(mood + 1, 0, NUM_MOODS - 1);
    else if (c == '-') newMood = constrain(mood - 1, 0, NUM_MOODS - 1);
    else if (c == '0') newMood = START_MOOD;

    if (newMood != mood) {
      mood = newMood;
      showMood();
    }
  }

  // Idle blinking on the normal face (non-blocking)
  if (MOODS[mood] == NORMAL) {
    unsigned long now = millis();
    if (!blinking && now >= nextBlink) {
      blinking = true;
      blinkEnd = now + 150;
      drawFace(oled, BLINK);
    } else if (blinking && now >= blinkEnd) {
      blinking = false;
      nextBlink = now + random(2500, 5000);
      drawFace(oled, NORMAL);
    }
  }
}
