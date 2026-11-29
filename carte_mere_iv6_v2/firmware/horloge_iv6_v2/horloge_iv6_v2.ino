// Horloge VFD IV-6 — carte mère v2 (100 % traversant)
// ATmega328P-PU 16 MHz + DS1307 + 4 x (SN74HC595N -> TD62783APG)
//
// Câblage des segments : choisir la carte avec CARTE_V3 ci-dessous.
//   v1 / v2 : 595 QH -> a, QG -> b ... QB -> g, QA -> DP ; envoi LSBFIRST, bit0 = a ... bit6 = g, bit7 = DP.
//   v3      : 595 QB -> a, QC -> b ... QH -> g, QA -> DP (puces tournées) ; envoi MSBFIRST, bit0 = DP, bit1 = a ... bit7 = g.
//   Séparateur (deux points) : D6 -> étage BC547/BC557 -> J5 broches 4 et 5 (PWM = même luminosité que les chiffres).
//   Potentiomètre de réglage : A0 (curseur), utilisé en mode réglage.
//
// Utilisation :
//   MODE : heure -> secondes -> réglage des heures -> réglage des minutes -> heure
//   En réglage : tourner le potentiomètre choisit la valeur, + / - ajustent d'une unité.
//   Hors réglage : + / - règlent la luminosité.
//
// Compilation : carte "Arduino Uno". Bibliothèque : RTClib (Adafruit).
// Programmation par le connecteur ISP avec un Uno en "Arduino as ISP" :
//   Outils > Programmateur > "Arduino as ISP", puis Croquis > "Téléverser avec un programmateur".
//   Puce neuve : faire d'abord Outils > "Graver la séquence d'initialisation" (règle les fusibles 16 MHz).
#include <SPI.h>
#include <Wire.h>
#include <RTClib.h>

// Brochage (numéros Arduino)
const uint8_t PIN_SQW   = 2;   // DS1307 SQW/OUT (1 Hz)
const uint8_t BTN_MODE  = 3;
const uint8_t BTN_PLUS  = 4;
const uint8_t BTN_MOINS = 5;
const uint8_t PIN_SEP   = 6;   // séparateur (étage à transistors), PWM
const uint8_t PIN_OE    = 9;   // /OE commun des 595 (PWM, actif bas) : luminosité
const uint8_t PIN_LATCH = 10;  // RCLK des 595
const uint8_t PIN_POT   = A0;  // curseur du potentiomètre de réglage
const uint8_t PIN_FIL   = 7;   // v3 : coupure des filaments (2N2905), LOW = filaments allumés
const bool AVEC_POT      = true;  // false pour la carte v1_sans_potentiometre (A0 en l'air) ; true pour v2 et v3
// MOSI = 11 (SER du 1er 595), SCK = 13. SDA = A4, SCL = A5.

const bool CARTE_V3 = true;      // true pour la carte v3 (puces tournées, porte-tubes centrés)
// Chiffres en notation a = bit0 ... g = bit6 ; converti selon la carte dans seg()
const uint8_t DIG7[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};
uint8_t seg(uint8_t chiffre) { return CARTE_V3 ? (uint8_t)(DIG7[chiffre] << 1) : DIG7[chiffre]; }
const uint8_t DP = CARTE_V3 ? 0x01 : 0x80;

// Correction de dérive du DS1307 (secondes ajoutées chaque nuit à 3 h). Ex. -2 si elle avance de 2 s/jour.
const int8_t CORRECTION_S_PAR_JOUR = 0;

RTC_DS1307 rtc;
enum Mode { HEURE, SECONDES, REGLE_H, REGLE_M } mode = HEURE;
int lum = 200;                 // 10..255

void envoyer(uint8_t d1, uint8_t d2, uint8_t d3, uint8_t d4) {
  // Chaîne : MOSI -> 595 chiffre 1 -> 2 -> 3 -> 4 : le premier octet envoyé finit au chiffre 4.
  SPI.beginTransaction(SPISettings(1000000, CARTE_V3 ? MSBFIRST : LSBFIRST, SPI_MODE0));
  SPI.transfer(d4); SPI.transfer(d3); SPI.transfer(d2); SPI.transfer(d1);
  SPI.endTransaction();
  digitalWrite(PIN_LATCH, HIGH); digitalWrite(PIN_LATCH, LOW);
}

void appliquerLum() { analogWrite(PIN_OE, 255 - lum); }

bool appui(uint8_t pin) {           // front descendant avec anti-rebond simple
  static uint32_t t[6];
  if (!digitalRead(pin) && millis() - t[pin] > 250) { t[pin] = millis(); return true; }
  return false;
}

// Potentiomètre : renvoie la nouvelle valeur (0..nb-1) seulement quand on le tourne
// franchement dans une autre zone (hystérésis), sinon -1.
int zonePot = -1;
int lirePot(int nb) {
  if (!AVEC_POT) return -1;                           // pas de potentiomètre : réglage aux boutons
  long v = 0;
  for (uint8_t i = 0; i < 8; i++) v += analogRead(PIN_POT);
  v /= 8;
  int z = min(nb - 1, (int)(v * nb / 1024));
  if (zonePot < 0) { zonePot = z; return -1; }       // première lecture : on ne change rien
  const int H = 6;                                    // marge d'hystérésis (points d'ADC)
  long bas = (long)zonePot * 1024 / nb, haut = (long)(zonePot + 1) * 1024 / nb;
  if (v < bas - H || v >= haut + H) { zonePot = z; return z; }
  return -1;
}

void setup() {
  pinMode(PIN_OE, OUTPUT); digitalWrite(PIN_OE, HIGH);     // tubes éteints au démarrage
  pinMode(PIN_LATCH, OUTPUT); digitalWrite(PIN_LATCH, LOW);
  pinMode(PIN_SEP, OUTPUT); digitalWrite(PIN_SEP, LOW);
  pinMode(PIN_FIL, OUTPUT); digitalWrite(PIN_FIL, LOW);      // allume les filaments (sans effet sur v1/v2)
  pinMode(BTN_MODE, INPUT_PULLUP); pinMode(BTN_PLUS, INPUT_PULLUP); pinMode(BTN_MOINS, INPUT_PULLUP);
  pinMode(PIN_SQW, INPUT);                                   // rappel 10k sur la carte
  SPI.begin();
  envoyer(0, 0, 0, 0);
  appliquerLum();
  rtc.begin();
  if (!rtc.isrunning()) rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));   // 1er démarrage
  rtc.writeSqwPinMode(DS1307_SquareWave1HZ);
}

void loop() {
  DateTime n = rtc.now();
  int h = n.hour(), m = n.minute(), s = n.second();

  // --- boutons
  if (appui(BTN_MODE)) { mode = (Mode)((mode + 1) % 4); zonePot = -1; }
  bool plus = appui(BTN_PLUS), moins = appui(BTN_MOINS);
  if (mode == REGLE_H) {
    int p = lirePot(24);
    if (p >= 0) h = p;
    else if (plus || moins) h = (h + (plus ? 1 : 23)) % 24;
    if (p >= 0 || plus || moins) rtc.adjust(DateTime(n.year(), n.month(), n.day(), h, m, 0));
  } else if (mode == REGLE_M) {
    int p = lirePot(60);
    if (p >= 0) m = p;
    else if (plus || moins) m = (m + (plus ? 1 : 59)) % 60;
    if (p >= 0 || plus || moins) rtc.adjust(DateTime(n.year(), n.month(), n.day(), h, m, 0));
  } else if (plus || moins) {
    lum = constrain(lum + (plus ? 25 : -25), 10, 255);
    appliquerLum();
  }

  // --- correction de dérive, une fois par nuit
  static int8_t dernierJour = -1;
  if (CORRECTION_S_PAR_JOUR && h == 3 && m == 0 && s == 30 && n.day() != dernierJour) {
    dernierJour = n.day();
    rtc.adjust(n + TimeSpan(CORRECTION_S_PAR_JOUR));
  }

  // --- affichage
  bool tic = digitalRead(PIN_SQW);                // 1 Hz du DS1307 : séparateur qui clignote
  bool clignoteReglage = (millis() % 600) < 300;
  uint8_t a, b, c, d;
  if (mode == SECONDES) { a = seg(m / 10); b = seg(m % 10); c = seg(s / 10); d = seg(s % 10); }
  else                  { a = seg(h / 10); b = seg(h % 10); c = seg(m / 10); d = seg(m % 10); }
  if (mode == REGLE_H && !clignoteReglage) { a = 0; b = 0; }
  if (mode == REGLE_M && !clignoteReglage) { c = 0; d = 0; }
  envoyer(a, b, c, d);
  analogWrite(PIN_SEP, (mode >= REGLE_H || tic) ? lum : 0);   // séparateur, même luminosité que les chiffres
  delay(20);
}
