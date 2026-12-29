/**
 * Gesture controlled LED bulb
 * with tof sensor
 */

#include "Adafruit_VL53L0X.h"
Adafruit_VL53L0X lox = Adafruit_VL53L0X();

// declare array of last 10 measures for moving average
int last[10] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0};

// hand distances, in mm
const int MAX = 600;     // farther than this: ignored
const int MIN = 0;       // a hand close to the sensor turns the light off too
const int OFF_MAX = 250; // up to here: off
const int ON_MIN = 450;  // from here: full light, dimmer in between
const uint8_t MAX_INVALID = 5; // consecutive bad readings before the field is considered free
const unsigned long FADE_MS = 2000; // fade time from 0 to 255
// the light moves only while the hand is almost still, so pulling it away changes nothing
const int STILL_MM = 30;
const unsigned long STILL_MS = 250;
const int LEVEL_MM = 5; // smaller changes of the mean distance don't change the level
const unsigned long SENSOR_TIMEOUT_MS = 200; // measure never completed: start another one


void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println(F("Starting..."));
  pinMode(9, OUTPUT); // Pin 9 is PWM on Timer1 and can be changed to go faster!
  //TCCR1B = (TCCR1B & 0b11111000) | 0x01; // faster: ~31 kHz

  analogWrite(9, 0);
   if (!lox.begin()) {
    Serial.println(F("Failed to boot VL53L0X"));
    while(1) {
      // error: no VL53L0X detected
      // turn on off lamp
      analogWrite(9, 255);
      delay(1000);
      analogWrite(9, 0);
      delay(1000);
    }
  }
  
}

// in flash, read it with pgm_read_byte()
const uint8_t dimmer[256] PROGMEM = {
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


unsigned long t0 =0;

uint8_t currentPWM = 0;
uint8_t targetPWM  = 0;

unsigned long c = 0;
uint8_t invalidCount = 0;
int stillRef = 0;             // distance where the hand stopped
unsigned long stillSince = 0; // and when
int levelRef = 0;             // distance that set the current level
unsigned long lastFade = 0;
unsigned long fadeRest = 0; // remainder of the fade division, keeps FADE_MS accurate
bool fading = false;          // true while the light can move towards targetPWM
bool measuring = false;
unsigned long measureStart = 0;

// moves the light one small step at a time, independently from the sensor
void updateFade() {
  unsigned long now = millis();
  unsigned long elapsed = now - lastFade;
  lastFade = now;
  if (!fading || currentPWM == targetPWM) {
    fadeRest = 0;
    return;
  }
  fadeRest += elapsed * 255;
  unsigned long steps = fadeRest / FADE_MS;
  fadeRest %= FADE_MS;
  if (steps == 0) return;
  if (currentPWM < targetPWM) currentPWM += min(steps, (unsigned long)(targetPWM - currentPWM));
    else currentPWM -= min(steps, (unsigned long)(currentPWM - targetPWM));
  analogWrite(9, currentPWM);
}

void loop() {

  updateFade();

  // the measure runs in background, so the fade is not blocked
  unsigned long now = millis();
  if (!measuring) {
    measuring = true;
    measureStart = now;
    lox.startRange();
    return;
  }
  bool timeout = now - measureStart > SENSOR_TIMEOUT_MS;
  if (!timeout && !lox.isRangeComplete()) return;
  measuring = false;

  uint16_t mm = timeout ? 0xffff : lox.readRangeResult(); // 0xffff: error or nothing in sight
  uint8_t status = lox.readRangeStatus();
  // status 2 (weak signal) is what this sensor reports for a hand, with good distances
  bool valid = mm != 0xffff && (status == 0 || status == 2);

  if (!valid) {
    fading = false; // the light stays as it is
    // a few bad readings don't restart the wait
    if (invalidCount < MAX_INVALID) invalidCount++;
    if (invalidCount == MAX_INVALID) t0 = 0;
    return;
  }
  invalidCount = 0;

  // MEAN
  int x = mm;
  if (abs(x - stillRef) > STILL_MM) {
    stillRef = x;
    stillSince = now;
  }
  last[ c % 10 ] = x;
  c++;
  int d = 0;
  for(int i=0; i<10; i++) {
    d += last[i];
  }
  d = d/10;
  if (t0 == 0 && d >= MIN && d <= MAX) {
    t0 = now;
  }

  if (d < MIN || d > MAX) {
    t0 = 0;
    fading = false;
  } else if (x < MIN || x > MAX) {
    // the hand is leaving: the mean is still in range for a while
    fading = false;
  } else if (now - t0 > 1000 && now - stillSince >= STILL_MS) {
    // new level only from a still hand, then the fade goes on even if the hand trembles
    d = constrain(d, OFF_MAX, ON_MIN);
    // the two ends are always reached, or full light could stop just below the maximum
    if (abs(d - levelRef) > LEVEL_MM || d == OFF_MAX || d == ON_MIN) {
      levelRef = d;
      targetPWM = pgm_read_byte(&dimmer[map(d, OFF_MAX, ON_MIN, 0, 255)]);
    }
    fading = true;
  }
}
