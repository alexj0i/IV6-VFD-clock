# Horloge VFD IV-6

Horloge à 4 tubes VFD soviétiques **IV-6 (ИВ-6)**, conçue de A à Z sous KiCad 10 : carte mère, porte-tubes et firmware Arduino.
Carte 100 % traversante, alimentée en **USB-C 5 V**.

![Carte mère v3, dessus](docs/carte_mere_v3_dessus.png)

## Caractéristiques

- **4 tubes IV-6** montés sur des porte-tubes 30 × 30 mm enfichables, + séparateur (deux points)
- **ATmega328P-PU** à 16 MHz, programmé par le connecteur ISP
- **DS1307** + pile CR2032 : l'heure est conservée hors tension
- **Alimentation USB-C 5 V** (CC1/CC2 en 5,1 kΩ : compatible avec tout chargeur USB-C)
- **Convertisseur élévateur MC34063** 5 V → 25 V pour les grilles et les segments
- **4 × SN74HC595N + TD62783APG** : un registre à décalage et un driver haute tension par chiffre (affichage statique, sans multiplexage)
- **Coupure des filaments** par transistor PNP 2N2905 (extinction complète la nuit)
- **Luminosité réglable** par PWM sur /OE des 595
- **3 boutons** (MODE, +, −) et **potentiomètre** de réglage rapide de l'heure
- **Connecteur d'extension 2 × 5** : +5V, GND, RX, TX, D8, A1, A2, A3, SDA, SCL (I²C)

## Contenu du dépôt

| Dossier | Contenu |
|---|---|
| `carte_mere_iv6_v2/v3_avec_potentiometre/` | Projet KiCad 10 de la carte mère v3 (schéma, PCB, bibliothèques et modèles 3D) + `gerbers.zip` prêt pour JLCPCB |
| `carte_mere_iv6_v2/firmware/horloge_iv6_v2/` | Firmware Arduino |
| `carte_mere_iv6_v2/liste_composants_carte_mere_iv6_v3.xlsx` / `.ods` | Liste des composants |
| `porte_tube_iv6/` | Projet KiCad 10 du porte-tube IV-6 (bibliothèques, modèle 3D du tube, rendus) + `gbr.zip` |
| `docs/` | Rendus de la carte mère |

## Architecture

```
USB-C 5 V ──┬── ATmega328P ── SPI ──► 595 ► TD62783 ► tube 1
            │       │                  595 ► TD62783 ► tube 2
            │       ├── I²C ── DS1307  595 ► TD62783 ► tube 3
            │       │                  595 ► TD62783 ► tube 4
            │       └── D7 ──► 2N2905 ──► filaments (+5V_FIL)
            └── MC34063 ──► +25 V ──► TD62783 (VCC) + grilles
```

Chaque TD62783APG relie un segment au +25 V quand la sortie du 595 correspondante est à 1 ; une résistance de 22 kΩ ramène chaque segment à la masse quand il est éteint.

### Brochage de l'ATmega (numéros Arduino)

| Broche | Fonction |
|---|---|
| D2 | SQW du DS1307 (1 Hz) |
| D3 / D4 / D5 | Boutons MODE / + / − |
| D6 | Séparateur (PWM) |
| D7 | Coupure des filaments (LOW = allumés) |
| D9 | /OE des 595 (PWM, luminosité) |
| D10 | LATCH des 595 |
| D11 / D13 | MOSI / SCK (chaîne des 595) |
| A0 | Potentiomètre de réglage |
| A4 / A5 | SDA / SCL (DS1307 + extension) |

### Porte-tube

Carte 30 × 30 mm, fixée sur la carte mère par 4 entretoises M2. Résistance de filament 75 Ω ½ W (filament ≈ 1,0–1,1 V, 50 mA).

Connecteur 2 × 6 : 1 = +5 V filament, 2 = 0 V, 3 à 10 = segments a … g et DP, 11 = grille, 12 = détrompeur.

## Fabrication

Carte mère : 140 × 90 mm, 2 couches, 1,6 mm, HASL sans plomb.
Envoyer `carte_mere_iv6_v2/v3_avec_potentiometre/gerbers.zip` à JLCPCB (ou tout autre fabricant), sans pochoir ni assemblage.

Porte-tubes : `porte_tube_iv6/gbr.zip` (4 cartes nécessaires).

## Montage et mise en route

1. Souder tous les composants **sauf les puces** (supports DIP) et sans les porte-tubes.
2. Brancher l'USB-C : vérifier **5 V** et **24 à 26 V** en sortie du MC34063 (C12).
3. Hors tension, insérer les puces, puis les porte-tubes.
4. Programmer l'ATmega par le connecteur ISP (voir ci-dessous).
5. Tester un affichage « 88:88 » avec tous les points : le 25 V doit rester au-dessus de 24 V.

## Firmware

- IDE Arduino, carte **« Arduino Uno »**, bibliothèque **RTClib** (Adafruit).
- Pour cette carte, laisser `CARTE_V3 = true` et `AVEC_POT = true` en tête du fichier.
- Programmation avec un Arduino Uno en **« Arduino as ISP »** : *Outils → Programmateur → Arduino as ISP*, puis *Croquis → Téléverser avec un programmateur*.
  Puce neuve : faire d'abord *Outils → Graver la séquence d'initialisation* (fusibles pour le quartz 16 MHz).

Utilisation :

- **MODE** : heure → secondes → réglage des heures → réglage des minutes → heure
- En réglage : le potentiomètre choisit la valeur, **+ / −** ajustent d'une unité
- Hors réglage : **+ / −** règlent la luminosité

## État du projet

- Porte-tube IV-6 : fabriqué et testé.
- Carte mère v3 : en fabrication.

## Auteur

Alexian PRÉVOST — élève ingénieur à l'ENSEA.
