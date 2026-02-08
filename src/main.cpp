/**
 * Gesture controlled LED bulb
 * with tof sensor
 */

#include "Adafruit_VL53L0X.h"
Adafruit_VL53L0X lox = Adafruit_VL53L0X();

// declare array of last 10 measures for moving average
int last[10] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0};

void setup() {
  Serial.begin(115200);
  Serial.println(F("Starting..."));
  pinMode(DD5, OUTPUT); 
  analogWrite(DD5, 0);
   if (!lox.begin()) {
    Serial.println(F("Failed to boot VL53L0X"));
    while(1) {
      // error: no VL53L0X detected
      // turn on off lamp
      analogWrite(DD5, 255);
      delay(1000);
      analogWrite(DD5, 0);
      delay(1000);
    }
  }
  
}

void lights( int m ) {

}

unsigned long t0 =0;
int prev = 0;

unsigned long c = 0;
void loop() {

  VL53L0X_RangingMeasurementData_t measure;
  lox.rangingTest(&measure, false);

  int d=0;
  if (measure.RangeStatus != 4) {  // phase failures have incorrect data
    // MEAN
    int x = measure.RangeMilliMeter;
     last[ c % 10 ] = x;
    c++;
    d = 0;
    for(int i=0; i<10; i++) {
      d += last[i];
    }
    d = d/10;
    
    if (t0 == 0 && d > 100 && d < 400) {
      t0 = millis();
    }

  } else {
    t0 = 0;
  }
  if ( d < 100 ) d = 0;
  if ( d > 400 ) d = 0;

  if (d > 100 && d < 400) {

    if (d < 150) d= 150;
    if (d > 300) d= 300;
    
    int bulbPWM = map(d, 150, 300, 0, 255);
    if(millis() - t0 > 1000) {
      if (prev > bulbPWM) {
        for(int i=prev; i>=bulbPWM; i--) {
          analogWrite(DD5, i);
          delay(5);
        } 
      } else {
        for(int i=prev; i<=bulbPWM; i++) {
          analogWrite(DD5, i);
          delay(5);
        } 
      }
      Serial.println(bulbPWM);
      prev = bulbPWM;
    }
  } else {
    t0 = 0;
  }
}
