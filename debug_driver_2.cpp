#include <Arduino.h>
#include <Adafruit_TCS34725.h>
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

// Initialisation du Driver (Exemple de pins)
Driver monBateau = {
    0.0, 
    {STOP, 0, 9, 10, 11}, // Moteur 1: IN1=9, IN2=10, ENA=11
    {STOP, 0, 7, 8, 6}    // Moteur 2: IN3=7, IN4=8, ENB=6
};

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
    // 1. Calcul de l'angle interne (Différence entre les parois)
    // On multiplie par une sensibilité (ex: 5.0) corrige la direction
    float sensibilite = 5.0;
    if (distG > 100 || distD > 100) {
    d.angle = 0; // On avance tout droit si on ne voit pas de murs proches
    } else if (abs(distD - distG) < 2.0) { 
        d.angle = 0; // Si l'écart est < 2cm, on considère qu'on est droit
    }
    else{ 
    d.angle = (distD - distG) * sensibilite;
    }

    // 2. Sécurité : On limite l'angle pour ne pas saturer les moteurs
    d.angle = constrain(d.angle, -100, 100);

    // 3. Calcul de la puissance différentielle (ton système de tout à l'heure)
    float pwrG = vitesseBase + d.angle; 
    float pwrD = vitesseBase - d.angle;

    // 4. Attribution aux moteurs (0-255)
    d.motor_1.rpm = constrain(abs(pwrG), 0, 255);
    d.motor_2.rpm = constrain(abs(pwrD), 0, 255);

    // 5. Détermination automatique du sens (Marche avant/arrière)
    d.motor_1.mode = (pwrG >= 0) ? CLOCK_WISE : COUNTER_CLOCK_WISE;
    d.motor_2.mode = (pwrD >= 0) ? CLOCK_WISE : COUNTER_CLOCK_WISE;
}

void setup() {
    // Configuration des pins en SORTIE
    pinMode(monBateau.motor_1.pin_1, OUTPUT);
    pinMode(monBateau.motor_1.pin_2, OUTPUT);
    pinMode(monBateau.motor_1.pin_pwm, OUTPUT);
    
    pinMode(monBateau.motor_2.pin_1, OUTPUT);
    pinMode(monBateau.motor_2.pin_2, OUTPUT);
    pinMode(monBateau.motor_2.pin_pwm, OUTPUT);
}
void loop() {
    // EXEMPLE : Faire avancer le bateau à mi-vitesse
    monBateau.motor_1.mode = CLOCK_WISE;
    monBateau.motor_1.rpm = 50.0;
    
    monBateau.motor_2.mode = CLOCK_WISE;
    monBateau.motor_2.rpm = 50.0;

    // Appliquer les changements aux moteurs
    applyMotorSettings(monBateau.motor_1);
    applyMotorSettings(monBateau.motor_2);
}
/*if(lum.isRed() && (red_led == 0)){
    red_led++;
    green_led = 0;
  }
  else if(lum.isRed() && (red_led!=0)){
    monBateau.motor_1.mode = STOP;
    monBateau.motor_2.mode = STOP;
    applyMotorSettings(monBateau.motor_1);
    applyMotorSettings(monBateau.motor_2);
  }
  else if((red_led != 0) && !lum.isGeen()){
    updateCapteur(gauche);
    updateCapteur(droit);
    //calcule de redirection ou maintien 
    setDirection(monBateau, gauche.distance, droit.distance, -50);//vitesse de recule
    // Application au moteur
    applyMotorSettings(monBateau.motor_1);
    applyMotorSettings(monBateau.motor_2);  
  }
  else if ((red_led != 0) && lum.isGeen()){
    updateCapteur(gauche);
    updateCapteur(droit);
    //calcule de redirection ou maintien 
    setDirection(monBateau, gauche.distance, droit.distance, 150);//vitesse d'avence
    // Application au moteur
    applyMotorSettings(monBateau.motor_1);
    applyMotorSettings(monBateau.motor_2);
    red_led = 0;
    green_led++;
  }
  else if(lum.isGeen()){
    green_led++;
  }
  else if(green_led != 0){
    updateCapteur(gauche);
    updateCapteur(droit);
    //calcule de redirection ou maintien 
    setDirection(monBateau, gauche.distance, droit.distance, 150);//vitesse d'avence
    // Application au moteur
    applyMotorSettings(monBateau.motor_1);
    applyMotorSettings(monBateau.motor_2);
  }
  else if ((red_led == 0) && (green_led == 0)){
    monBateau.motor_1.mode = FREE_WHEEL;
    monBateau.motor_2.mode = FREE_WHEEL;
    applyMotorSettings(monBateau.motor_1);
    applyMotorSettings(monBateau.motor_2); 
  }*/