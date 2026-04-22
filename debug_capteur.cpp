#include <Arduino.h>
#include<Adafruit_TCS34725.h>
enum EtatCapteur { IDLE, TRIG, WAITING_FOR_ECHO, MEASURING };
struct Capteur {
  int trigPin; //(lance la detection)
  int echoPin; //(detecte le retour)
  EtatCapteur etat;
  unsigned long chrono;
  float distance;
};
Capteur gauche = {6, 7, IDLE, 0, 0.0};
Capteur droit  = {4, 5, IDLE, 0, 0.0};
unsigned long dernierAffichage = 0;
unsigned long maintenant;
void updateCapteur(Capteur &c) {
  switch (c.etat) { 
    case IDLE:
      // On décide de lancer une mesure toutes les 60ms
      if (micros() - c.chrono >= 60000) {
        digitalWrite(c.trigPin, HIGH);
        c.chrono = micros(); 
        c.etat = TRIG;
      }
      break;
    case TRIG:
      // On laisse le Trig à HIGH pendant 10 microsecondes
      if (micros() - c.chrono >= 10) {
        digitalWrite(c.trigPin, LOW);
        c.etat = WAITING_FOR_ECHO;
      }
      break;
    case WAITING_FOR_ECHO:
      if (digitalRead(c.echoPin) == HIGH) {
        c.chrono = micros(); // On note l'heure de début du retour
        c.etat = MEASURING;
        c.distance = -1.0;
      } 
      // Sécurité : si rien après 30ms, on abandonne
      else if (micros() - c.chrono > 30000) {
        c.etat = IDLE;
      }
      break;
    case MEASURING:
      if (digitalRead(c.echoPin) == LOW) {
        unsigned long duree = micros() - c.chrono;
        c.distance = (duree * 0.0343) / 2;
        c.chrono = micros(); // On repasse en millisecondes pour le délai IDLE
        c.etat = IDLE;
      }
      break;
  }
}
void setup() {
Serial.begin(115200);/*frequence d'horloge */
pinMode(gauche.trigPin, OUTPUT); 
pinMode(gauche.echoPin, INPUT);
pinMode(droit.trigPin, OUTPUT);  
pinMode(droit.echoPin, INPUT);
maintenant = micros();
digitalWrite(gauche.trigPin, LOW);
digitalWrite(droit.trigPin, LOW);
}
void loop() {
  updateCapteur(gauche);
  updateCapteur(droit);
  if (millis() - dernierAffichage >= 500) {
    Serial.print("G: "); Serial.print(gauche.distance);
    Serial.print(" | D: "); Serial.println(droit.distance);
    dernierAffichage = millis();
  }
 // put your main code here, to run repeatedly:
}