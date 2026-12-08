# SmartSTEG - Système intelligent d'éclairage

Système embarqué sur **Arduino** qui gère automatiquement l'éclairage en fonction de **la luminosité ambiante** et de **l'heure**, avec un mode **Été / Hiver** sélectionnable par bouton. L'objectif est de réduire la consommation d'énergie en n'allumant la lumière que lorsqu'elle est réellement utile.

Projet réalisé dans le cadre du module Systèmes Embarqués / IoT, Licence Génie Logiciel, ISIMA Mahdia. Simulation réalisée sous **Proteus**.

## Fonctionnalités

- Mesure de la luminosité par capteur **LDR**, avec hystérésis pour éviter le clignotement autour du seuil
- Lecture de l'heure réelle avec le module **RTC DS3231**
- Horaires d'éclairage différents selon la saison :

  | Mode | Plage horaire autorisée |
  |---|---|
  | Été | 19h30 - 23h30 |
  | Hiver | 17h00 - 23h00 |

- Bouton poussoir pour basculer Été / Hiver (avec anti-rebond), saison initiale déduite du mois
- Affichage en temps réel sur **écran LCD 16x2 I2C** : heure, saison, valeur LDR, état de la lampe
- Programme **non bloquant** : machine à états basée sur `millis()`, sans aucun `delay()`

## Logique de décision

```
             sombre ET dans l'horaire
  ETEINTE  ----------------------------->  ALLUMEE
           <-----------------------------
             lumineux OU hors horaire
```

## Matériel et câblage

| Composant | Broche Arduino |
|---|---|
| LDR (pont diviseur avec résistance 10 kΩ) | A0 |
| Module RTC DS3231 (SDA / SCL) | A4 / A5 |
| LCD 16x2 I2C, adresse 0x27 (SDA / SCL) | A4 / A5 |
| Bouton poussoir (vers GND, pull-up interne) | D2 |
| Lampe (LED + résistance 220 Ω, ou relais) | D8 |
| LED témoin du mode Été | D13 |

## Installation

1. Ouvrir `SmartSTEG/SmartSTEG.ino` dans l'**Arduino IDE**.
2. Installer les bibliothèques via *Outils > Gérer les bibliothèques* :
   - `RTClib` (Adafruit)
   - `LiquidCrystal I2C` (Frank de Brabander)
3. Sélectionner la carte **Arduino Uno**, puis téléverser.

Au premier démarrage, si le DS3231 a perdu l'heure, elle est réglée automatiquement à la date et l'heure de compilation.

## Paramètres modifiables

| Constante | Rôle | Valeur par défaut |
|---|---|---|
| `SEUIL_OBSCURITE` | Seuil ADC en dessous duquel il fait sombre | 400 |
| `HYSTERESIS` | Marge autour du seuil | 40 |
| `HORAIRE_ETE` / `HORAIRE_HIVER` | Plages horaires d'éclairage | voir tableau ci-dessus |

## Technologies

Arduino (C/C++), capteur LDR, RTC DS3231, LCD I2C, Proteus

## Auteur

**Wala Helal** - Étudiante en Génie Logiciel et Systèmes d'Information, ISIMA Mahdia
