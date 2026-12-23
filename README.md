# Station Météo ESP32 — Monitoring Environnemental Connecté

> Version 1.3 — Phase 3 complétée

**In short:** Connected indoor weather station built around an ESP32. It reads
temperature, humidity, pressure and air quality from three I2C sensors, shows
them on an OLED screen, and sends them to InfluxDB Cloud every 10 seconds over
a certificate-validated HTTPS connection, with a live Grafana dashboard. It ran
for 95 hours without a restart, with 99.97% of the expected data points received.

## Description

Station météo intérieure connectée basée sur ESP32 — acquisition
multi-capteurs (température, humidité, pression, eCO2, qualité d'air)
avec affichage OLED local, transmission WiFi et dashboard cloud
en temps réel via InfluxDB et Grafana.

<!-- IMAGE À AJOUTER : images/montage.jpg (photo du montage) -->

![Tableau de bord Grafana : dernières valeurs de température, humidité, pression, eCO2, AQI et TVOC](images/dashboard_valeurs.png)

![Température, humidité et pression du 18 au 22 décembre 2026](images/dashboard_climat.png)

*Tableau de bord Grafana — essai du 18 au 22 décembre 2026*

## Objectifs

- Concevoir un système embarqué de monitoring environnemental
- Implémenter une architecture IoT complète de bout en bout
- Combiner des capteurs redondants et filtrer leurs mesures

## Matériel

| Composant | Rôle | Interface |
|-----------|------|-----------|
| ESP32 DOIT DevKit V1 | Microcontrôleur principal | Maître I2C (SDA GPIO21, SCL GPIO22) |
| BME280 | Température, humidité, pression | I2C — 0x76 |
| ENS160 (module DKARDU) | eCO2, TVOC, AQI | I2C — 0x52 |
| AHT21 (même module) | Température, humidité (redondance) | I2C — 0x38 |
| OLED 0.96" SSD1306 | Affichage local | I2C — 0x3C |

![Schéma de câblage : BME280, ENS160 + AHT21 et OLED reliés en I2C à l'ESP32](images/stationmeteo.png)

*Bleu foncé : 3,3 V — violet : GND — bleu : SCL (GPIO22) — jaune : SDA (GPIO21)*

## Résultats

### Fiabilité — essai du 18 au 22 décembre 2026

| Mesure | Valeur |
|--------|--------|
| Durée sans redémarrage | 95 h (3 jours et 23 h) |
| Points reçus | 34 056 sur environ 34 068 attendus (99,97 %) |
| Intervalle médian entre deux points | 10,04 s |
| Interruptions de plus de 30 s | 2 (110 s et 50 s, le 21 décembre), cause non identifiée |

L'essai s'est terminé par un arrêt volontaire, pour installer la version
suivante du code.

### Biais de température de l'AHT21

En comparant les deux capteurs côte à côte (environ 22 °C pour le BME280,
24 °C pour l'AHT21), un écart constant d'environ 2 °C est apparu. Il est
attribué à la chaleur de l'ENS160, situé sur le même module. Cet écart est
soustrait avant le filtrage. Les valeurs brutes des deux capteurs sont
enregistrées depuis le 22 décembre 2026 pour vérifier ce décalage dans le temps.

<!-- GRAPHIQUE À AJOUTER après quelques jours : BME280, AHT21 corrigé et sortie du filtre -->

### Observation : l'eCO2 n'est pas une mesure de CO2

Le 21 décembre à 23 h 26, les TVOC sont passés de 70 à plus de 2 700 ppb en
deux minutes, et l'eCO2 de 496 à 1 353 ppm en même temps. La source n'a pas été
identifiée. Sur tout l'essai, les deux signaux sont fortement corrélés
(r ≈ 0,90).

![eCO2, AQI et TVOC du 18 au 22 décembre 2026](images/dashboard_air.png)

L'ENS160 ne mesure pas le CO2 : il l'estime à partir des gaz qu'il détecte. Un
eCO2 élevé ne prouve donc pas à lui seul qu'une pièce est occupée ou mal
aérée. Pour mesurer le CO2 lui-même, il faudrait un capteur dédié.

## Défis et solutions

### 1. Température fausse au démarrage

**Problème :** après chaque démarrage, la première température envoyée était
d'environ 14 °C alors que la pièce était à 21 °C.

**Cause :** l'estimation du filtre de Kalman partait de 0. Avec les paramètres
choisis, le premier gain vaut K ≈ 0,67 : la première valeur envoyée n'était donc
que 67 % de la vraie température.

**Solution :** la première mesure sert maintenant d'estimation initiale.

| Démarrage (22 décembre 2026) | 1er point | 2e | 3e | 4e |
|------------------------------|-----------|----|----|----|
| Avant, 13 h 03 | 14,30 °C | 19,63 °C | 20,66 °C | 21,04 °C |
| Avant, 13 h 07 | 14,22 °C | 19,53 °C | 20,58 °C | 20,97 °C |
| Après, 13 h 13 | 21,19 °C | 21,23 °C | 21,23 °C | 21,24 °C |

![Température envoyée lors des trois démarrages du 22 décembre 2026](images/kalman_avant_apres.png)

*Chaque point est une mesure reçue. Les deux creux viennent de l'ancien code.
Entre les points, Grafana relie simplement les valeurs : la station démarrait.*

### 2. Certificat SSL refusé

**Problème :** la connexion à InfluxDB échouait avec l'erreur -9984 (certificat
non vérifié). Le serveur étant hébergé chez AWS, le certificat racine d'Amazon
avait été supposé.

**Solution :** relever la vraie chaîne de certificats du serveur. Elle remonte à
ISRG Root X1 (Let's Encrypt), maintenant intégré au firmware. L'ESP32 vérifie
ainsi l'identité du serveur avant de lui envoyer le jeton d'accès.

### 3. Mesures perdues pendant les coupures de réseau

**Problème :** les données contenaient des trous, dont un de 10 minutes le
23 décembre. La station continuait de fonctionner, mais une mesure dont l'envoi
échouait était perdue. L'un des trous coïncide avec une panne du réseau
domestique ; la cause des autres n'est pas confirmée.

**Solution :** chaque mesure est horodatée et placée dans une file d'attente de
720 mesures (2 heures). Elle n'en sort qu'une fois sa réception confirmée. Au
retour du réseau, les mesures en attente sont envoyées par lots de 30.

**Test :** WiFi coupé volontairement pendant 5 minutes, le 23 décembre 2026.

| Mesure | Résultat |
|--------|----------|
| Mesures prises pendant la coupure | 32 |
| Mesures reçues après le retour du WiFi | 32 |
| Plus grand écart entre deux mesures | 11 s |

### 4. Un capteur en panne qui faussait ou arrêtait la station

**Problème :** après un recâblage, plus aucun des quatre modules I2C ne
répondait. Le BME280 avait été branché à l'envers et bloquait le bus partagé.
Un second BME280 a ensuite envoyé 181 °C et -136 hPa, probablement à cause d'un
mauvais contact, et la station a transmis ces valeurs sans les vérifier.

**Diagnostic :** quatre pannes simultanées étant peu probables, la cause devait
être commune. Un programme de test I2C et le retrait du BME280 l'ont confirmé :
les trois autres modules ont aussitôt répondu.

**Solution :**

- Un capteur absent n'arrête plus la station, qui le cherche toutes les 60 s.
- Une mesure physiquement impossible est refusée au lieu d'être envoyée.
- Si un seul capteur de température est valide, il est utilisé seul.

**Vérification :** testée sans BME280 le 23 décembre 2026, la station a continué à
envoyer les mesures de l'AHT21 et de l'ENS160, sans aucune pression. Appliquées
aux 34 018 mesures exportées de l'essai de décembre, les limites choisies n'en
auraient refusé aucune.

## Phases du projet

| Phase | Description | Statut |
|-------|-------------|--------|
| Phase 1 | Prise en main ESP32 | ✅ Complétée |
| Phase 2 | Intégration capteurs + OLED | ✅ Complétée |
| Phase 3 | WiFi + InfluxDB + Grafana Cloud | ✅ Complétée |
| Phase 4 | Batterie + Deep Sleep + Alertes + Boîtier | 🔒 À venir |

## Progression détaillée

### ✅ Phase 1 — Prise en main ESP32

- Clignotement LED intégrée (`blink`)
- Communication Serial Monitor (`Serial_Monitor`, `led_control`)
- Git + GitHub configurés avec SSH
- Release v1.0 publiée

### ✅ Phase 2 — Intégration capteurs + OLED

- Schéma de câblage réalisé dans Cirkit Designer
- Code complet écrit et pushé (`station_meteo.ino`)
  - BME280 : température, humidité, pression
  - AHT21 : température, humidité (redondance + validation croisée)
  - ENS160 : eCO2, TVOC, AQI avec compensation BME280
  - OLED : 3 pages défilantes + barre de warm-up au démarrage
- Tous les capteurs reçus, soudés et testés
- Calibration initiale ENS160 complétée

### ✅ Phase 3 — WiFi + InfluxDB + Grafana Cloud

- Connexion WiFi avec reconnexion automatique
- Credentials sécurisés via `secrets.h` + `.gitignore`
- Moyenne BME280 + AHT21 lissée par un filtre de Kalman (température et humidité)
- Correction de biais AHT21 : offset empirique de 2.0°C
- Envoi InfluxDB Cloud toutes les 10 secondes via HTTP line protocol,
  valeurs filtrées et valeurs brutes de chaque capteur
- File d'attente de 2 heures pour ne pas perdre de mesures pendant une coupure
- Fonctionnement maintenu si un capteur est absent ou en panne
- Certificat SSL validé — ISRG Root X1 (Let's Encrypt)
- Dashboard Grafana Cloud : température, humidité, pression, eCO2, TVOC, AQI

### 🔒 Phase 4 — Batterie + Deep Sleep + Alertes + Boîtier

- Deep Sleep 15-20 minutes (autonomie ~2 jours théoriques)
- LED RGB + Buzzer + Alertes email
- Boîtier 3D + PCB personnalisé
- Choix de l'alimentation : voir [DECISION.md, section 7](DECISION.md#7-alimentation-phase-4--décision-en-attente)

## Installation

1. Installer Arduino IDE 2.x et la carte **esp32 by Espressif Systems**.
2. Installer les bibliothèques listées plus bas avec le gestionnaire de
   bibliothèques.
3. Câbler les modules selon le [schéma](#matériel).
4. Créer un bucket et un jeton d'écriture dans InfluxDB Cloud.
5. Dans `phase3/station_meteo/`, copier `secrets.h.example` sous le nom
   `secrets.h`, puis y inscrire le WiFi, les accès InfluxDB et le certificat
   ISRG Root X1.
6. Ouvrir `station_meteo.ino`, choisir la carte **DOIT ESP32 DEVKIT V1** et
   téléverser. Maintenir le bouton BOOT au besoin.
7. Ouvrir le moniteur série à 115200 bauds : `code 204 OK` confirme l'envoi.

`secrets.h` est exclu du dépôt et ne doit jamais être publié.

## Structure du dépôt

```
Station-meteo-ESP32/
├── README.md
├── DECISION.md
├── .gitignore
├── images/
├── phase1/
│   ├── README.md
│   ├── Blink/
│   ├── Serial_Monitor/
│   └── led_control/
├── phase2/
│   ├── README.md
│   └── station_meteo/
│       └── station_meteo.ino
└── phase3/
    ├── README.md
    └── station_meteo/
        ├── station_meteo.ino
        └── secrets.h.example
```

## Environnement de développement

**Logiciels :** Arduino IDE 2.x · Git 2.47 · Pilote CP2102

**Carte :** esp32 by Espressif Systems 3.3.8

**Bibliothèques Arduino :** Adafruit BME280 2.3.0 · Adafruit SSD1306 2.5.17 · Adafruit GFX 1.12.6 · DFRobot ENS160 1.0.1 · Adafruit AHTX0 2.0.6

**Services Cloud :** InfluxDB Cloud (time-series) · Grafana Cloud (dashboard)

## Documentation

- [Décisions techniques](DECISION.md) — choix des capteurs et justifications
