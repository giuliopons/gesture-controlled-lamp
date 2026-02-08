/**
 * Gesture controlled LED bulb
 * with tof sensor
 */

#include "Adafruit_VL53L0X.h"
Adafruit_VL53L0X lox = Adafruit_VL53L0X();

int last[10] = {0};

const int MAX = 400;
const int MIN = 30;
const int EDGE = 50;

const uint8_t dimmer[256] = {
  0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  2,2,2,2,2,2,2,2,2,2,2,3,3,3,3,3,
  3,3,3,3,3,4,4,4,4,4,4,4,
  4,4,4,4,5,5,5,5,5,5,5,6,6,6,6,6,
  6,6,6,6,6,7,7,7,7,7,7,7,
  7,7,7,7,8,8,8,8,8,8,8,9,9,9,9,9,
  9,9,9,9,9,10,10,10,10,10,10,10,
  10,10,10,10,11,11,11,11,11,11,11,12,12,12,12,12,
  12,12,13,13,13,14,14,14,14,15,15,15,
  16,16,16,16,17,17,17,18,18,18,18,19,19,19,20,20,
  20,20,21,21,21,22,22,22,22,23,23,23,24,24,24,24,
  25,25,25,26,26,26,26,27,27,27,28,
  29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,44,
  45,46,47,48,49,50,51,52,53,54,55,56,57,58,59,60,
  61,62,63,64,65,66,67,68,69,70,71,72,73,74,75,76,
  77,78,79,80,81,82,83,84,85,86,87,88,89,90,91,92,
  93,94,95,96,97,98,99,100,101,102,103,104,105,110,125,140,
  160,190,220,255
};

uint8_t currentPWM = 0;
uint8_t targetPWM  = 0;

unsigned long lastFade = 0;
const unsigned long FADE_STEP_MS = 5;

unsigned long t0 = 0;
unsigned long c = 0;

void setup() {
  Serial.begin(115200);
  delay(100);

  pinMode(9, OUTPUT);
  TCCR1B = (TCCR1B & 0b11111000) | 0x01; // Timer1 ~31 kHz
  analogWrite(9, 0);

  if (!lox.begin()) {
    while (1) {
      analogWrite(9, 255);
      delay(1000);
      analogWrite(9, 0);
      delay(1000);
    }
  }
}

void loop() {

  VL53L0X_RangingMeasurementData_t measure;
  lox.rangingTest(&measure, false);

  int d = 0;

  if (measure.RangeStatus != 4) {
    last[c % 10] = measure.RangeMilliMeter;
    c++;

    for (int i = 0; i < 10; i++) d += last[i];
    d /= 10;

    if (t0 == 0 && d > MIN && d < MAX) {
      t0 = millis();
    }
  } else {
    t0 = 0;
  }

  if (d < MIN || d > MAX) {
    targetPWM = 0;
    t0 = 0;
  } else {

    if (d < MIN + EDGE) d = MIN + EDGE;
    if (d > MAX - EDGE) d = MAX - EDGE;

    int idx = map(d, MIN + EDGE, MAX - EDGE, 0, 255);
    targetPWM = dimmer[idx];
  }

  // fade non bloccante
  if (millis() - lastFade >= FADE_STEP_MS) {
    lastFade = millis();

    if (currentPWM < targetPWM) currentPWM++;
    else if (currentPWM > targetPWM) currentPWM--;

    analogWrite(9, currentPWM);
  }
}
