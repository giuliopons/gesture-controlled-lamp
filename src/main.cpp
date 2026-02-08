/**
 * Gesture controlled LED bulb
 * with tof sensor
 */

#include "Adafruit_VL53L0X.h"
Adafruit_VL53L0X lox = Adafruit_VL53L0X();

// declare array of last 10 measures for moving average
int last[10] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0};

const int MAX = 400;
const int MIN = 30;
const int EDGE = 50;


void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println(F("Starting..."));
  pinMode(9, OUTPUT); // Pin 9 is PWM on Timer1 and can be changed to go faster!
  TCCR1B = (TCCR1B & 0b11111000) | 0x01; // faster: ~31 kHz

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

const uint8_t dimmer[256] = {
  0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  2,2,2,2,2,2,2,2,2,2, 2, 3, 3, 3, 3, 3,
  3,3,3,3,3,4,4,4,4,4,4,4,
  4,4,4,4,5,5,5,5,5,5, 5, 6, 6, 6, 6, 6,
  6,6,6,6,6,7,7,7,7,7,7,7,
  7,7,7,7,8,8,8,8,8,8, 8, 9, 9, 9, 9, 9,
  9,9,9,9,9,10,10,10,10,10,10,10,
  10,10,10,10,11,11,11,11,11,11, 11, 12, 12, 12, 12, 12,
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
int prev = 0;

unsigned long c = 0;
void loop() {

  VL53L0X_RangingMeasurementData_t measure;
  lox.rangingTest(&measure, false);

  int d=0;
  if (measure.RangeStatus != 4) {
    // MEAN
    int x = measure.RangeMilliMeter;
     last[ c % 10 ] = x;
    c++;
    d = 0;
    for(int i=0; i<10; i++) {
      d += last[i];
    }
    d = d/10;
    
    if (t0 == 0 && d > MIN && d < MAX) {
      t0 = millis();
    }

  } else {
    t0 = 0;
  }
  if ( d < MIN || d > MAX) {
    d = 0;
    t0 = 0;
  } else {

    if (d < MIN + EDGE) d= MIN + EDGE;
    if (d > MAX - EDGE) d= MAX - EDGE;
    
    int bulbPWM = dimmer[ map(d, MIN + EDGE, MAX - EDGE, 0, 255) ];
    if(millis() - t0 > 1000) {
      if (prev > bulbPWM) {
        for(int i=prev; i>=bulbPWM; i--) {
          analogWrite(9, i);
          Serial.print("-");
          delay(5);
        } 
      } else {
        for(int i=prev; i<=bulbPWM; i++) {
          analogWrite(9, i);
          Serial.print("+");
          delay(5);
        } 
      }
      Serial.print("dist: ");
      Serial.print(d);
      Serial.print(" pwm: ");
      Serial.println(bulbPWM);
      prev = bulbPWM;
    }
  }
}
