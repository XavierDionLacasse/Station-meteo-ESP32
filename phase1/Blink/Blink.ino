/*
  Blink — Phase 1

  La LED intégrée de l'ESP32 clignote 3 fois rapidement, puis fait une
  pause d'une seconde. Adapté de l'exemple Blink d'Arduino (domaine public).
*/

// Exécuté une seule fois au démarrage
void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
}

// Exécuté en boucle
void loop() {
  for (int i = 0; i < 3; i++) {
    digitalWrite(LED_BUILTIN, HIGH);
    delay(200);
    digitalWrite(LED_BUILTIN, LOW);
    delay(200);
  }
  delay(1000);
}
