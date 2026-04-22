#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_TCS34725.h> //librairie capteur ultrason

#define coeffR 1.0f
#define coeffG 1.1
#define coeffB 1.1
#define led_pin 2
#define chite_pin 3

int R_final;
int G_final;
int B_final;
int R_cal;
int G_cal;
int B_cal;
unsigned long dernierCheckLumiere = 0;

enum EtatCapteur { IDLE, TRIG, WAITING_FOR_ECHO, MEASURING };
struct Capteur {
  int trigPin;
  int echoPin;
  EtatCapteur etat;
  unsigned long chrono;
  float distance;
};

Capteur gauche = {6, 7, IDLE, 0, 0.0};// trig : 6 ,echo : 7
Capteur droit  = {4, 5, IDLE, 0, 0.0};// trig : 4 ,echo : 5
unsigned long dernierAffichage = 0;
unsigned long maintenant;

Adafruit_TCS34725 tcs = Adafruit_TCS34725(TCS34725_INTEGRATIONTIME_50MS, TCS34725_GAIN_16X);

typedef enum {
    CLOCK_WISE,         // Avant
    COUNTER_CLOCK_WISE, // Arrière
    FREE_WHEEL,         // Roue libre (pas de courant)
    STOP                // Freinage actif
} Mode;

typedef struct {
    Mode mode;
    int rpm; // Vitesse (0.0 à 255.0 pour le PWM)
    int pin_1; // IN1 ou IN3
    int pin_2; // IN2 ou IN4
    int pin_pwm; // Pin ENA ou ENB (nécessaire pour la vitesse)
} Motor;

typedef struct {
    float angle;
    Motor motor_1;
    Motor motor_2;
} Driver;

// Initialisation du Driver 
Driver monBateau = {
    0.0, //angle du bateau 
    {STOP, 0, 8, 9, 10}, // Moteur 1: IN1=9, IN2=8, ENA=10
    {STOP, 0, 13, 12, 11}    // Moteur 2: IN3=13, IN4=12, ENB=11
};

void updateCapteur(Capteur &c) {
  switch (c.etat) { 
    case IDLE:
      // On décide de lancer une mesure toutes les 60ms / 100µs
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
      // Sécurité : si rien après 30ms, on abandonne /50µs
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

void updatelumiere(int *red_val, int *green_val,int *blue_val) {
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
  R_cal = ((float)r / c * 255.0);
  G_cal = ((float)g / c * 255.0);
  B_cal = ((float)b / c * 255.0);
}
*red_val = (int)(R_cal * coeffR);
*green_val = (int)(G_cal * coeffG);
*blue_val = (int)(B_cal * coeffB);
}

struct CouleurDetection {
  int r, g, b;
  // Cette fonction vérifie si c'est rouge
  bool isRed() {
    return (r >= 200 && g <= 180);
      
  }
  // Cette fonction vérifie si c'est vert
  bool isGeen() {
    return(g >= 180 && r <= 250); 
  }
};

CouleurDetection lum;

// --- FONCTION DE MISE À JOUR PHYSIQUE ---
void applyMotorSettings(Motor &m) {
    switch (m.mode) {
        case CLOCK_WISE:
            digitalWrite(m.pin_1, HIGH);
            digitalWrite(m.pin_2, LOW);
            analogWrite(m.pin_pwm, (int)m.rpm);
            break;
            
        case COUNTER_CLOCK_WISE:
            digitalWrite(m.pin_1, LOW);
            digitalWrite(m.pin_2, HIGH);
            analogWrite(m.pin_pwm, (int)m.rpm);
            break;
            
        case FREE_WHEEL:
            digitalWrite(m.pin_1, LOW);
            digitalWrite(m.pin_2, LOW);
            analogWrite(m.pin_pwm, 0);
            break;
            
        case STOP:
            digitalWrite(m.pin_1, HIGH);
            digitalWrite(m.pin_2, HIGH);
            analogWrite(m.pin_pwm, 255); // Freinage max
            break;
    }
}

void setDirection(Driver &d, float distG, float distD, float vitesseBase) {
  //Calcul de l'angle interne (Différence entre les parois)
  // On multiplie par une sensibilité (ex: 5.0)
  float sensibilite = 10.0;// a addaptée 
  if (distG > 100 || distD > 100) {
    d.angle = 0; // On avance tout droit si on ne voit pas de murs proches
  } else if (abs(distD - distG) < 2.0) { 
    d.angle = 0; // Si l'écart est < 2cm, on considère qu'on est droit
  }
  else{ 
  d.angle = (distD - distG) * sensibilite;
  }

  //Sécurité : On limite l'angle pour ne pas saturer les moteurs
  d.angle = constrain(d.angle, -100, 100);

  //Calcul de la puissance différentielle (ton système de tout à l'heure)
  float pwrG = vitesseBase + d.angle; 
  float pwrD = vitesseBase - d.angle;

  //Attribution aux moteurs (0-255)
  d.motor_1.rpm = constrain(abs(pwrG), 0, 255);
  d.motor_2.rpm = constrain(abs(pwrD), 0, 255);

  //Détermination automatique du sens (Marche avant/arrière)
  d.motor_1.mode = (pwrG >= 0) ? CLOCK_WISE : COUNTER_CLOCK_WISE;
  d.motor_2.mode = (pwrD >= 0) ? CLOCK_WISE : COUNTER_CLOCK_WISE;
}
enum Comportement { NAVIGATION_AVANT, NAVIGATION_ARRIERE, ARRET, ATTENTE };
Comportement etatActuel = ATTENTE;
void setup() {
  pinMode (chite_pin,INPUT_PULLUP);
  Serial.begin(115200);/*frequence d'horloge */
  pinMode(gauche.trigPin, OUTPUT); 
  pinMode(gauche.echoPin, INPUT);
  pinMode(droit.trigPin, OUTPUT);  
  pinMode(droit.echoPin, INPUT);
  maintenant = micros();
  digitalWrite(gauche.trigPin, LOW);
  digitalWrite(droit.trigPin, LOW);
  pinMode(led_pin, OUTPUT);
  digitalWrite(led_pin, HIGH);
  //pres a détecte lum
  if (tcs.begin()) {
    Serial.println("Found sensor");
    digitalWrite(led_pin, LOW);
  } else {
    Serial.println("No TCS34725 found ... check your connections");
    while (1);
  }
  // Configuration des pins en SORTIE
  pinMode(monBateau.motor_1.pin_1, OUTPUT);
  pinMode(monBateau.motor_1.pin_2, OUTPUT);
  pinMode(monBateau.motor_1.pin_pwm, OUTPUT);
    
  pinMode(monBateau.motor_2.pin_1, OUTPUT);
  pinMode(monBateau.motor_2.pin_2, OUTPUT);
  pinMode(monBateau.motor_2.pin_pwm, OUTPUT);

  monBateau.motor_1.mode = FREE_WHEEL;
  monBateau.motor_2.mode = FREE_WHEEL;
}

void loop() {
  unsigned long maintenantMs = millis();

  // 1. On ne check la lumière que toutes les 200ms
  if (maintenantMs - dernierCheckLumiere >= 200) {
    updatelumiere(&lum.r, &lum.g, &lum.b);
    dernierCheckLumiere = maintenantMs;
    // LOGIQUE DE DÉCISION
    if (lum.isRed()) {
        etatActuel = ARRET;
    } 
    else if (lum.isGeen()) {
        etatActuel = NAVIGATION_AVANT;
    }
    else if (etatActuel == ARRET && !lum.isRed()) {
        etatActuel = NAVIGATION_ARRIERE;
    }
    else if (chite_pin == LOW){
      etatActuel = ATTENTE;
    }
  }

  // 2. On met à jour les capteurs de distance TOUT LE TEMPS
  // Même en ATTENTE, pour avoir des valeurs prêtes
  updateCapteur(gauche);
  updateCapteur(droit);

  // 3. EXÉCUTION DES MOUVEMENTS
  float vitesse = 0;
  switch (etatActuel) {
    case ARRET:
      monBateau.motor_1.mode = STOP;
      monBateau.motor_2.mode = STOP;
      break;

    case NAVIGATION_ARRIERE:
      vitesse = -50;//a addaptée
      (monBateau, gauche.distance, droit.distance, vitesse);
      break;

    case NAVIGATION_AVANT:
      vitesse = 150;//a addaptée
      setDirection(monBateau, gauche.distance, droit.distance, vitesse);
      break;

    case ATTENTE:
      monBateau.motor_1.mode = FREE_WHEEL;
      monBateau.motor_2.mode = FREE_WHEEL;
      break;
  }

  // 4. Affichage plus lent pour ne pas saturer le moniteur série
  if (maintenantMs - dernierAffichage >= 500) {
    Serial.print(monBateau.motor_1.rpm);Serial.print(" | ");Serial.print(monBateau.motor_2.rpm);
    Serial.print(" | G: "); Serial.print(gauche.distance);
    Serial.print(" | D: "); Serial.println(droit.distance);
    dernierAffichage = maintenantMs;
  }

  applyMotorSettings(monBateau.motor_1);
  applyMotorSettings(monBateau.motor_2);
}


