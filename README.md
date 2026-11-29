<div align="center">

# Horloge VFD IV-6

**Horloge à 4 tubes fluorescents soviétiques IV-6 (ИВ-6), conçue de A à Z : électronique, PCB et firmware.**

![KiCad](https://img.shields.io/badge/KiCad-10-314CB0?logo=kicad&logoColor=white)
![Arduino](https://img.shields.io/badge/Arduino-ATmega328P-00878F?logo=arduino&logoColor=white)
![PCB](https://img.shields.io/badge/PCB-2%20couches%20·%20100%25%20traversant-555)
![Alim](https://img.shields.io/badge/alim-USB--C%205%20V-555)
![État](https://img.shields.io/badge/état-carte%20v3%20en%20fabrication-orange)

<img src="docs/carte_mere_v3_assemblee.png" alt="Carte mère v3 avec ses 4 porte-tubes" width="850">

*Carte mère v3 avec les 4 porte-tubes en place (rendu)*

</div>

---

## Sommaire

- [Caractéristiques](#caractéristiques)
- [Architecture](#architecture)
- [Les cartes](#les-cartes)
- [Fabrication](#fabrication)
- [Montage et mise en route](#montage-et-mise-en-route)
- [Firmware](#firmware)
- [Contenu du dépôt](#contenu-du-dépôt)

## Caractéristiques

| | |
|---|---|
| **Affichage** | 4 tubes VFD IV-6 + séparateur (deux points), pilotage statique sans multiplexage |
| **Microcontrôleur** | ATmega328P-PU à 16 MHz, programmé par ISP |
| **Horloge temps réel** | DS1307 + pile CR2032 : l'heure est gardée hors tension |
| **Alimentation** | USB-C 5 V, compatible avec tout chargeur USB-C |
| **Haute tension** | Élévateur MC34063 5 V → 25 V pour grilles et segments |
| **Pilotage** | 4 × SN74HC595N (registres à décalage) + 4 × TD62783APG (drivers 50 V) |
| **Luminosité** | Réglable par PWM, coupure complète des filaments (2N2905) |
| **Commandes** | 3 boutons (MODE, +, −) + potentiomètre de réglage rapide |
| **Extension** | Connecteur 2 × 5 : UART, I²C, D8, A1–A3, 5 V |
| **PCB** | 140 × 90 mm, 2 couches, 100 % composants traversants |

## Architecture

```mermaid
flowchart LR
    USB[USB-C 5 V] --> MCU[ATmega328P]
    USB --> BOOST[MC34063<br/>5 V → 25 V]
    USB --> FIL[2N2905<br/>coupure filaments]
    MCU -- I²C --> RTC[DS1307<br/>+ CR2032]
    MCU -- SPI --> SR[4 × 74HC595]
    SR --> DRV[4 × TD62783]
    BOOST --> DRV
    DRV -- segments + grille --> TUBES[4 × IV-6]
    FIL -- filaments --> TUBES
    MCU -- D7 --> FIL
    BTN[Boutons + potentiomètre] --> MCU
```

Chaque chiffre a son propre 74HC595 et son propre TD62783APG : quand une sortie du 595 passe à 1, le driver relie le segment au +25 V. Une résistance de 22 kΩ ramène chaque segment à la masse quand il est éteint.

<details>
<summary><b>Brochage de l'ATmega (numéros Arduino)</b></summary>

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

</details>

## Les cartes

### Carte mère v3

| Dessus | Dessous |
|:---:|:---:|
| <img src="docs/carte_mere_v3_dessus.png" width="420"> | <img src="docs/carte_mere_v3_dessous.png" width="420"> |

### Porte-tube IV-6

Petite carte de 30 × 30 mm qui reçoit un tube, fixée sur la carte mère par 4 entretoises M2 et branchée par un connecteur 2 × 6.

| Dessus | Dessous |
|:---:|:---:|
| <img src="docs/porte_tube_dessus.png" width="300"> | <img src="docs/porte_tube_dessous.png" width="300"> |

<details>
<summary><b>Connecteur du porte-tube</b></summary>

| Broche | Signal |
|---|---|
| 1 | +5 V filament |
| 2 | 0 V |
| 3 à 10 | Segments a … g et DP |
| 11 | Grille |
| 12 | Détrompeur |

Filament alimenté à ≈ 1,0–1,1 V / 50 mA par une résistance de 75 Ω ½ W.

</details>

## Fabrication

| Carte | Fichier | Quantité |
|---|---|---|
| Carte mère | [`carte_mere_iv6_v2/v3_avec_potentiometre/gerbers.zip`](carte_mere_iv6_v2/v3_avec_potentiometre/gerbers.zip) | 1 |
| Porte-tube | [`porte_tube_iv6/gbr.zip`](porte_tube_iv6/gbr.zip) | 4 |

Réglages JLCPCB : 2 couches, FR-4, 1,6 mm, HASL sans plomb, sans pochoir ni assemblage.
La liste des composants est dans [`liste_composants_carte_mere_iv6_v3.xlsx`](carte_mere_iv6_v2/liste_composants_carte_mere_iv6_v3.xlsx).

## Montage et mise en route

1. Souder tous les composants **sauf les puces** (sur supports DIP), sans les porte-tubes.
2. Brancher l'USB-C et mesurer : **5 V** sur la carte, **24 à 26 V** sur C12.
3. Hors tension, insérer les puces, puis les porte-tubes.
4. Programmer l'ATmega (voir [Firmware](#firmware)).
5. Afficher « 88:88 » avec tous les points : le 25 V doit rester au-dessus de 24 V.

## Firmware

Le code est dans [`carte_mere_iv6_v2/firmware/horloge_iv6_v2/`](carte_mere_iv6_v2/firmware/horloge_iv6_v2/).

- IDE Arduino, carte **Arduino Uno**, bibliothèque **RTClib** (Adafruit).
- Pour la carte v3 : `CARTE_V3 = true` et `AVEC_POT = true` (réglages par défaut).
- Programmation avec un Arduino Uno en **Arduino as ISP** : *Outils → Programmateur → Arduino as ISP*, puis *Croquis → Téléverser avec un programmateur*.
  Sur une puce neuve, faire d'abord *Outils → Graver la séquence d'initialisation*.

| Bouton | Action |
|---|---|
| **MODE** | Heure → secondes → réglage des heures → réglage des minutes |
| **+ / −** | Luminosité ; en réglage, ajuste la valeur d'une unité |
| **Potentiomètre** | En réglage, choisit directement la valeur |

## Contenu du dépôt

```
.
├── carte_mere_iv6_v2/
│   ├── v3_avec_potentiometre/   projet KiCad 10 de la carte mère + gerbers.zip
│   ├── firmware/horloge_iv6_v2/ firmware Arduino
│   └── liste_composants_carte_mere_iv6_v3.xlsx / .ods
├── porte_tube_iv6/              projet KiCad 10 du porte-tube + gbr.zip
└── docs/                        rendus
```

---

<div align="center">

Alexian PRÉVOST · élève ingénieur à l'ENSEA

</div>
