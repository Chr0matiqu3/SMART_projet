#include <Arduino.h>
#include <Adafruit_TCS34725.h>
unsigned char moteur_1_av = 9;
unsigned char moteur_1_ar = 10;
unsigned char moteur_2_av = 11;
unsigned char moteur_2_ar = 12;
void setup(){
    pinMode(moteur_1_av,OUTPUT);
    pinMode(moteur_1_ar,OUTPUT);
    pinMode(moteur_2_av,OUTPUT);
    pinMode(moteur_2_ar,OUTPUT);
}

typedef enum {
    CLOCK_WISE,
    COUNTER_CLOCK_WISE,
    FREE_WHEEL,
    STOP
}Mode;

typedef struct {
    Mode mode;
    float rpm;
    int pin_1;
    int pin_2;   
}Motor;

typedef struct {
    float angle;
    Motor motor_1;
    Motor motor_2;
}Driver;


void loop(){
    // Rotate the Motor A clockwise
digitalWrite(moteur_2_av, LOW);
digitalWrite(moteur_2_ar, HIGH);
/*analogWrite(speed_2,255);*/
analogWrite(moteur_1_ar, 100);
analogWrite(moteur_1_av, 100);
delay(2);
/*
// Motor A
digitalWrite(moteur_1_av, HIGH);
digitalWrite(moteur_1_ar, HIGH);
analogWrite(speed_1,0);
delay(500);
// Rotate the Motor B clockwise
digitalWrite(moteur_2_av, HIGH);
digitalWrite(moteur_2_ar, LOW);
analogWrite(speed_2,255);
delay(2000);
// Motor B
digitalWrite(moteur_2_av, HIGH);
digitalWrite(moteur_2_ar, HIGH);
analogWrite(speed_2,0);
delay(500);
// Rotates the Motor A counter-clockwise
digitalWrite(moteur_1_av, LOW);
digitalWrite(moteur_1_ar, HIGH);
analogWrite(speed_1,255);
delay(2000);
// Motor A
digitalWrite(moteur_1_av, HIGH);
digitalWrite(moteur_1_ar, HIGH);
analogWrite(speed_1,0);
delay(500);
// Rotates the Motor B counter-clockwise
digitalWrite(moteur_2_av, LOW);
digitalWrite(moteur_2_ar, HIGH);
analogWrite(speed_2,255);
delay(2000);
// Motor B
digitalWrite(moteur_2_av, HIGH);
digitalWrite(moteur_2_ar, HIGH);
analogWrite(speed_2,0);
delay(500);*/
}