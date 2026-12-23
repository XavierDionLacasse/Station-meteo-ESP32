# Phase 3 — WiFi + InfluxDB + Grafana Cloud

> Statut : ✅ Complétée

## Objectifs

- Connecter l'ESP32 au réseau WiFi avec reconnexion automatique
- Combiner BME280 + AHT21 et lisser le résultat par un filtre de Kalman
- Envoyer les données vers InfluxDB Cloud avec SSL validé
- Visualiser les données en temps réel sur Grafana Cloud

## Fonctionnalités implémentées

### WiFi

- Connexion au démarrage avec timeout de 10 secondes
- Reconnexion automatique toutes les 30 secondes si déconnecté
- Credentials sécurisés dans `secrets.h` (exclu du dépôt via `.gitignore`)

### Combinaison des capteurs — Filtre de Kalman

- Correction de biais AHT21 : offset empirique de 2.0°C (chaleur ENS160)
- Moyenne BME280 + AHT21, lissée par un filtre de Kalman à une dimension
- Filtre initialisé avec la première mesure

### InfluxDB Cloud

- Envoi toutes les 10 secondes via HTTP line protocol
- SSL validé — certificat ISRG Root X1 (Let's Encrypt) embarqué dans le firmware
- Synchronisation NTP au démarrage pour validation du certificat
- Measurement : `meteo`, tag : `location=salon`
- Fields : `temperature`, `humidite`, `pression`, `eco2`, `tvoc`, `aqi`
- Fields bruts : `temperature_bme`, `temperature_aht` (sans correction),
  `humidite_bme`, `humidite_aht`
- Fields de diagnostic : `uptime` (s), `wifi_connecte` (0 ou 1), `wifi_rssi` (dBm),
  `echecs_envoi` (nombre depuis le démarrage), `code_echec` (dernier échec)
- Fields d'état : `bme_ok`, `aht_ok`, `ens_ok` (1 = mesure valide, 0 = absent,
  en panne ou en préchauffage)
- File d'attente de 720 mesures (2 h) pendant les coupures de réseau

### Tolérance aux pannes

- Capteur absent : la station continue et le cherche toutes les 60 s
- Mesure impossible : refusée, affichée `--` à l'écran

### Diagnostic série (115200 bauds)

- État du WiFi et de la synchronisation NTP au démarrage
- À chaque envoi : code HTTP (204 = succès), signal WiFi, statut de l'ENS160

### Grafana Cloud

- Dashboard **Station Météo ESP32** avec 6 panels :
  - Température (°C) — moyenne filtrée
  - Humidité (%) — moyenne filtrée
  - Pression (hPa)
  - eCO2 (ppm)
  - TVOC (ppb)
  - AQI

## Structure des fichiers

<pre>
```
phase3/
└── station_meteo/
    ├── station_meteo.ino   — code principal
    ├── secrets.h           — credentials (non versionné)
    └── secrets.h.example   — template vide (versionné)
```
</pre>

## Décisions techniques

Voir [DECISION.md](../DECISION.md) — sections 9 à 13.

## Prochaine étape

[Phase 4](../DECISION.md#7-alimentation-phase-4--décision-en-attente) — Batterie + Deep Sleep + LED RGB + Buzzer + Alertes email + Boîtier 3D + PCB
