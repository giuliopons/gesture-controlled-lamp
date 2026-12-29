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
const unsigned long STEP_MS = 8; // one dimmer position, about 2 s from off to full light

// 14 bit PWM: 256 levels are too few, the steps are visible when the light is low
const uint16_t PWM_TOP = 16383;
const uint16_t PWM_MIN = 128; // lowest light

// position on the dimmer (0-255) to PWM: every step is +2%, so the eye sees an even change
uint16_t brightness(uint8_t pos) {
  if (pos < 8) return 0;
  return PWM_MIN * pow((float)PWM_TOP / PWM_MIN, (pos - 8) / 247.0) + 0.5;
}

int ref = 0;             // where the hand stopped
unsigned long since = 0; // and when
int d = 0;               // smoothed distance
uint8_t currentPos = 0;  // dimmer position, 0-255
uint8_t targetPos = 0;
unsigned long lastStep = 0;

void setup() {
  Serial.begin(115200);
  pinMode(LED, OUTPUT);
  if (!lox.begin()) {
    Serial.println(F("Failed to boot VL53L0X"));
    while (1) { // blink: no sensor
      digitalWrite(LED, HIGH);
      delay(1000);
      digitalWrite(LED, LOW);
      delay(1000);
    }
  }

  // Timer1 on pin 9: phase correct, 14 bit, 488 Hz. Don't use analogWrite() on this pin
  OCR1A = 0;
  TCCR1A = _BV(COM1A1) | _BV(WGM11);
  TCCR1B = _BV(WGM13) | _BV(CS10);
  ICR1 = PWM_TOP; // can be written only after the mode is set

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
  if (currentPos != targetPos && now - lastStep >= STEP_MS) {
    lastStep = now;
    currentPos += currentPos < targetPos ? 1 : -1;
    OCR1A = brightness(currentPos);
  }

  if (!lox.isRangeComplete()) return;
  int x = readDistance();

  if (x > MAX) {            // no hand: keep the light as it is
    targetPos = currentPos;
    ref = x;
    since = now;
  } else if (abs(x - ref) > STILL_MM) { // hand moving: wait for it to stop
    ref = d = x;
    since = now;
  } else {
    d += (x - d) / 8;       // integer division also hides changes under 8 mm
    if (now - since >= STILL_MS) {
      targetPos = map(constrain(d, OFF_MAX, ON_MIN), OFF_MAX, ON_MIN, 0, 255);
    }
  }
}
