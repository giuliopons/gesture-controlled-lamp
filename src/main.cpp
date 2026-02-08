// gesture control

#include "Adafruit_VL53L0X.h"

Adafruit_VL53L0X lox = Adafruit_VL53L0X();

void setup() {
  Serial.begin(115200);
  pinMode(DD5, OUTPUT); 
  analogWrite(DD5, 0);
 
   if (!lox.begin()) {
    Serial.println(F("Failed to boot VL53L0X"));
    while(1);
  }
  
}

void lights( int m ) {

}

unsigned long t0 =0;
int prev = 0;

void loop() {

  VL53L0X_RangingMeasurementData_t measure;
  lox.rangingTest(&measure, false);

  int d=0;
  if (measure.RangeStatus != 4) {  // phase failures have incorrect data
    // MEAN
    for(int i = 0; i < 10; i++) {
      d += measure.RangeMilliMeter;
      delay(10);
    }
    d /= 10;
    
    //Serial.print("Distance (mm): "); Serial.print(d);
    if (t0 == 0 && d > 100 && d < 400) {
      t0 = millis();
    }

  } else {
    //Serial.print(" out of range ");
    t0 = 0;
  }
  if ( d < 100 ) d = 0;
  if ( d > 400 ) d = 0;

  if (d > 100 && d < 400) {

    if (d < 150) d= 150;
    if (d > 300) d= 300;
    d = d/10 * 10;
    int bulbPWM = map(d, 150, 300, 0, 255);
    Serial.print(" PWM: "); 
    Serial.print(bulbPWM);
    if(millis() - t0 > 1000) {
      Serial.print("  * " );
      Serial.print(" prev: " );
      Serial.print(prev);
      Serial.print(" -> " );
      Serial.print(bulbPWM);
      Serial.print(" " );
      if (prev > bulbPWM) {
        for(int i=prev; i>=bulbPWM; i--) {
          analogWrite(DD5, i);
          Serial.print("+");
          delay(5);
        } 
      } else {
        for(int i=prev; i<=bulbPWM; i++) {
          analogWrite(DD5, i);
          Serial.print("-");
          delay(5);
        } 
      }
      
      prev = bulbPWM;
    }
    Serial.println();
  } else {
    t0 = 0;
  }
  

}
