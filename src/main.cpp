/**
 * Gesture controlled LED bulb
 * with tof sensor
 */

#include "Adafruit_VL53L0X.h"
Adafruit_VL53L0X lox = Adafruit_VL53L0X();

const int LED = 9;       // PWM on Timer1

// hand distances, in mm
const int OFF_MAX = 150; // up to here: off
const int ON_MIN = 450;  // from here: full light, dimmer in between
const int MAX = 600;     // farther than this: ignored

// the light changes only when the hand stops
const int STILL_MM = 40;
const unsigned long STILL_MS = 500;
const unsigned long STEP_MS = 8; // one PWM step, about 2 s from 0 to 255

// from 2 to 255 every step is the same percentage, so the eye sees an even change
// in flash, read it with pgm_read_byte()
const uint8_t dimmer[256] PROGMEM = {
    0,   0,   0,   0,   0,   0,   0,   0,   2,   2,   2,   2,   2,   2,   2,   2,
    2,   2,   2,   2,   3,   3,   3,   3,   3,   3,   3,   3,   3,   3,   3,   3,
    3,   3,   3,   3,   3,   4,   4,   4,   4,   4,   4,   4,   4,   4,   4,   4,
    4,   4,   5,   5,   5,   5,   5,   5,   5,   5,   5,   5,   6,   6,   6,   6,
    6,   6,   6,   6,   6,   7,   7,   7,   7,   7,   7,   7,   8,   8,   8,   8,
    8,   8,   9,   9,   9,   9,   9,   9,  10,  10,  10,  10,  10,  11,  11,  11,
   11,  11,  12,  12,  12,  12,  13,  13,  13,  13,  14,  14,  14,  15,  15,  15,
   15,  16,  16,  16,  17,  17,  17,  18,  18,  18,  19,  19,  19,  20,  20,  21,
   21,  22,  22,  22,  23,  23,  24,  24,  25,  25,  26,  26,  27,  27,  28,  28,
   29,  29,  30,  31,  31,  32,  32,  33,  34,  34,  35,  36,  37,  37,  38,  39,
   40,  40,  41,  42,  43,  44,  44,  45,  46,  47,  48,  49,  50,  51,  52,  53,
   54,  55,  56,  57,  59,  60,  61,  62,  63,  65,  66,  67,  68,  70,  71,  73,
   74,  76,  77,  79,  80,  82,  83,  85,  87,  88,  90,  92,  94,  96,  97,  99,
  101, 103, 105, 108, 110, 112, 114, 116, 119, 121, 123, 126, 128, 131, 133, 136,
  139, 142, 144, 147, 150, 153, 156, 159, 162, 166, 169, 172, 176, 179, 183, 186,
  190, 194, 198, 201, 205, 210, 214, 218, 222, 227, 231, 236, 240, 245, 250, 255
};

int ref = 0;             // where the hand stopped
unsigned long since = 0; // and when
int d = 0;               // smoothed distance
uint8_t currentPWM = 0;
uint8_t targetPWM = 0;
unsigned long lastStep = 0;

void setup() {
  Serial.begin(115200);
  pinMode(LED, OUTPUT);
  if (!lox.begin()) {
    Serial.println(F("Failed to boot VL53L0X"));
    while (1) { // blink: no sensor
      analogWrite(LED, 255);
      delay(1000);
      analogWrite(LED, 0);
      delay(1000);
    }
  }
  lox.startRangeContinuous();
}

// distance in mm, or more than MAX if there is nothing or the reading is bad
int readDistance() {
  uint16_t mm = lox.readRangeResult();
  uint8_t status = lox.readRangeStatus();
  // a hand gives status 2 (weak signal) on this sensor, with good distances
  if (mm > MAX || (status != 0 && status != 2)) return MAX + 1;
  return mm;
}

void loop() {
  unsigned long now = millis();

  // light: one step at a time towards the target
  if (currentPWM != targetPWM && now - lastStep >= STEP_MS) {
    lastStep = now;
    currentPWM += currentPWM < targetPWM ? 1 : -1;
    analogWrite(LED, currentPWM);
  }

  if (!lox.isRangeComplete()) return;
  int x = readDistance();

  if (x > MAX) {            // no hand: keep the light as it is
    targetPWM = currentPWM;
    ref = x;
    since = now;
  } else if (abs(x - ref) > STILL_MM) { // hand moving: wait for it to stop
    ref = d = x;
    since = now;
  } else {
    d += (x - d) / 8;       // integer division also hides changes under 8 mm
    if (now - since >= STILL_MS) {
      int idx = map(constrain(d, OFF_MAX, ON_MIN), OFF_MAX, ON_MIN, 0, 255);
      targetPWM = pgm_read_byte(&dimmer[idx]);
    }
  }
}
