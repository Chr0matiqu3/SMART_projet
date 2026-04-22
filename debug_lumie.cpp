#include<arduino.h>
#include <Wire.h>
#include "Adafruit_TCS34725.h"

/* Example code for the Adafruit TCS34725 breakout library 

  Connect SCL    to analog 5
  Connect SDA    to analog 4
  Connect VDD    to 3.3V DC
  Connect GROUND to common ground 
*/
// Adafruit_TCS34725 tcs = Adafruit_TCS34725();

/* Initialise with specific int time and gain values */
Adafruit_TCS34725 tcs = Adafruit_TCS34725(TCS34725_INTEGRATIONTIME_50MS, TCS34725_GAIN_16X);
//coefficient a detreminé
float coeffR = 1;
float coeffG = 1.1;
float coeffB = 1.1;
int R_final;
int G_final;
int B_final;
int R_cal;
int G_cal;
int B_cal;
void setup(void) {
  Serial.begin(115200);

  if (tcs.begin()) {
    Serial.println("Found sensor");
  } else {
    Serial.println("No TCS34725 found ... check your connections");
    while (1);
  }

  // Now we're ready to get readings!
}

void loop(void) {
  uint16_t r, g, b, c, colorTemp, lux;

  tcs.getRawData(&r, &g, &b, &c);
  // colorTemp = tcs.calculateColorTemperature(r, g, b);
  colorTemp = tcs.calculateColorTemperature_dn40(r, g, b, c);
  lux = tcs.calculateLux(r, g, b);

// On sature à 65535 pour éviter les bugs
if (r > 65535) r = 65535;
if (g > 65535) g = 65535;
if (b > 65535) b = 65535;
if (c > 0) { // Éviter la division par zéro
  R_cal = (int)((float)r / c * 255.0);
  G_cal = (int)((float)g / c * 255.0);
  B_cal = (int)((float)b / c * 255.0);
}
R_final = (float)R_cal * coeffR;
G_final = (float)G_cal * coeffG;
B_final = (float)B_cal * coeffB;

 /* Serial.print("Color Temp: "); Serial.print(colorTemp, DEC); Serial.print(" K - ");
  Serial.print("Lux: "); Serial.print(lux, DEC); Serial.print(" - ");*/
  Serial.print("R: "); Serial.print(R_final, DEC); Serial.print(" ");
  Serial.print("G: "); Serial.print(G_final, DEC); Serial.print(" ");
  Serial.print("B: "); Serial.print(B_final, DEC); Serial.print(" ");
 /* Serial.print("C: "); Serial.print(c, DEC); Serial.print(" ");*/
  Serial.println(" ");
  delay(200);
  if(R_final >= 200 && G_final <= 180){
    Serial.println("c'est rouge");
  }
  if(G_final >= 180 && R_final <= 250)
  {
    Serial.println("c'est vert");
  }
  
}