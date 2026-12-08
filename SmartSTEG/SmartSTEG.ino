/*
 * SmartSTEG - Systeme intelligent d'eclairage automatique
 * --------------------------------------------------------
 * L'eclairage s'allume selon la luminosite (capteur LDR) ET l'heure (module RTC DS3231).
 * Un bouton permet de basculer entre le mode Ete et le mode Hiver,
 * chaque saison ayant ses propres horaires d'eclairage.
 * Programme non bloquant : machine a etats basee sur millis() (aucun delay()).
 *
 * Materiel : Arduino Uno, LDR + resistance 10k, DS3231, LCD 16x2 I2C,
 *            bouton poussoir, LED/relais d'eclairage.
 * Auteur   : Wala Helal - ISIMA Mahdia
 */

#include <Wire.h>
#include <RTClib.h>
#include <LiquidCrystal_I2C.h>

// ----- Brochage -----
const uint8_t PIN_LDR     = A0;
const uint8_t PIN_BOUTON  = 2;   // INPUT_PULLUP, appui = LOW
const uint8_t PIN_LAMPE   = 8;   // LED ou relais
const uint8_t PIN_LED_SAISON = 13;

// ----- Parametres -----
const int SEUIL_OBSCURITE = 400;   // valeur ADC : en dessous = sombre
const int HYSTERESIS      = 40;    // evite le clignotement autour du seuil
const unsigned long PERIODE_MESURE = 500;   // ms
const unsigned long PERIODE_LCD    = 1000;  // ms
const unsigned long ANTI_REBOND    = 50;    // ms

// Horaires d'eclairage autorise [debut, fin[ en minutes depuis minuit
struct Horaire { uint16_t debut; uint16_t fin; };
const Horaire HORAIRE_ETE   = { 19 * 60 + 30, 23 * 60 + 30 };  // 19h30 -> 23h30
const Horaire HORAIRE_HIVER = { 17 * 60,      23 * 60 };       // 17h00 -> 23h00

enum Saison { ETE, HIVER };
enum EtatLampe { ETEINTE, ALLUMEE };

RTC_DS3231 rtc;
LiquidCrystal_I2C lcd(0x27, 16, 2);

Saison saison = HIVER;
EtatLampe etat = ETEINTE;
int valeurLdr = 0;
bool rtcOk = false;

unsigned long tMesure = 0, tLcd = 0, tRebond = 0;
int dernierBouton = HIGH, etatBouton = HIGH;

bool dansHoraire(const DateTime &t, const Horaire &h) {
  uint16_t m = t.hour() * 60 + t.minute();
  return (h.debut <= h.fin) ? (m >= h.debut && m < h.fin)
                            : (m >= h.debut || m < h.fin);  // plage sur minuit
}

void lireBouton(unsigned long now) {
  int lecture = digitalRead(PIN_BOUTON);
  if (lecture != dernierBouton) tRebond = now;
  if (now - tRebond > ANTI_REBOND && lecture != etatBouton) {
    etatBouton = lecture;
    if (etatBouton == LOW) {                     // front descendant = appui
      saison = (saison == ETE) ? HIVER : ETE;
      digitalWrite(PIN_LED_SAISON, saison == ETE);
      Serial.print(F("Mode : "));
      Serial.println(saison == ETE ? F("ETE") : F("HIVER"));
    }
  }
  dernierBouton = lecture;
}

void mettreAJourLampe(const DateTime &t) {
  const Horaire &h = (saison == ETE) ? HORAIRE_ETE : HORAIRE_HIVER;
  bool horaireOk = !rtcOk || dansHoraire(t, h);

  // Machine a etats avec hysteresis sur la luminosite
  switch (etat) {
    case ETEINTE:
      if (horaireOk && valeurLdr < SEUIL_OBSCURITE - HYSTERESIS) etat = ALLUMEE;
      break;
    case ALLUMEE:
      if (!horaireOk || valeurLdr > SEUIL_OBSCURITE + HYSTERESIS) etat = ETEINTE;
      break;
  }
  digitalWrite(PIN_LAMPE, etat == ALLUMEE ? HIGH : LOW);
}

void afficherLcd(const DateTime &t) {
  char ligne[17];
  lcd.setCursor(0, 0);
  if (rtcOk) snprintf(ligne, sizeof(ligne), "%02d:%02d  %s    ", t.hour(), t.minute(),
                      saison == ETE ? "ETE  " : "HIVER");
  else       snprintf(ligne, sizeof(ligne), "RTC absente %s", saison == ETE ? "E" : "H");
  lcd.print(ligne);
  lcd.setCursor(0, 1);
  snprintf(ligne, sizeof(ligne), "LDR:%4d %s ", valeurLdr, etat == ALLUMEE ? "ON " : "OFF");
  lcd.print(ligne);
}

void setup() {
  Serial.begin(9600);
  pinMode(PIN_BOUTON, INPUT_PULLUP);
  pinMode(PIN_LAMPE, OUTPUT);
  pinMode(PIN_LED_SAISON, OUTPUT);

  lcd.init();
  lcd.backlight();
  lcd.print(F("  SmartSTEG  "));

  rtcOk = rtc.begin();
  if (rtcOk && rtc.lostPower()) {
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));  // regle l'heure a la compilation
  }
  // Saison initiale selon le mois (avril -> septembre = ete)
  if (rtcOk) {
    uint8_t mois = rtc.now().month();
    saison = (mois >= 4 && mois <= 9) ? ETE : HIVER;
  }
  digitalWrite(PIN_LED_SAISON, saison == ETE);
}

void loop() {
  unsigned long now = millis();
  lireBouton(now);

  if (now - tMesure >= PERIODE_MESURE) {
    tMesure = now;
    valeurLdr = analogRead(PIN_LDR);
    mettreAJourLampe(rtcOk ? rtc.now() : DateTime());
  }

  if (now - tLcd >= PERIODE_LCD) {
    tLcd = now;
    afficherLcd(rtcOk ? rtc.now() : DateTime());
  }
}
