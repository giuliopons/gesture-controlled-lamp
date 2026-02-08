// gesture control

#include "Adafruit_VL53L0X.h"
#include <Adafruit_NeoPixel.h>

Adafruit_VL53L0X lox = Adafruit_VL53L0X();
Adafruit_NeoPixel pixels(3, 2, NEO_GRB + NEO_KHZ800);

void setup() {
  Serial.begin(115200);
  pixels.begin();
   if (!lox.begin()) {
    Serial.println(F("Failed to boot VL53L0X"));
    while(1);
  }

}

void lights( int m ) {
  pixels.clear();
  pixels.show();


  for(int i=0; i<m; i++) { // For each pixel...

    pixels.setPixelColor(i, pixels.Color(0, 150, 0));

    pixels.show();

  }

}



void loop() {

  VL53L0X_RangingMeasurementData_t measure;
  lox.rangingTest(&measure, false);

  int d=0;
  if (measure.RangeStatus != 4) {  // phase failures have incorrect data
    d = measure.RangeMilliMeter;
    Serial.print("Distance (mm): "); Serial.print(d);
  } else {
    Serial.print(" out of range ");
  }
  if ( d < 150 ) d = 0;
  if ( d > 300 ) d = 0;

  if (d > 150 && d < 300) {
    int m = map(d, 150, 300, 1, 4);
    lights(m);
    Serial.print(" ");
    Serial.println(m);
    
  } else {
    lights(0);
  }
  Serial.println();

}
