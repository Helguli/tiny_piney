#include <Arduino.h>
#include <avr/sleep.h>
#include <avr/interrupt.h>

const uint8_t BTN_PIN = 2; // PB2 (7. fizikai láb)
const uint8_t pins[4] = {0, 1, 3, 4}; // L0=PB0, L1=PB1, L2=PB3, L3=PB4

// A 12 LED lábpárjai: {HIGH láb indexe, LOW láb indexe}
const uint8_t ledMap[12][2] = {
  {0, 1}, {1, 0}, // LED 1, 2
  {0, 2}, {2, 0}, // LED 3, 4
  {0, 3}, {3, 0}, // LED 5, 6
  {1, 2}, {2, 1}, // LED 7, 8
  {1, 3}, {3, 1}, // LED 9, 10
  {2, 3}, {3, 2}  // LED 11, 12
};

ISR(INT0_vect) {
  // Csak az ébresztéshez kell
}

// Minden charlieplex láb lekapcsolása (magas impedanciás állapot)
void allLedsOff() {
  for (uint8_t i = 0; i < 4; i++) {
    pinMode(pins[i], INPUT);
    digitalWrite(pins[i], LOW); // Belső felhúzó kikapcsolása
  }
}

// Egy konkrét LED (0..11) bekapcsolása
void lightLed(uint8_t index) {
  allLedsOff();
  if (index >= 12) return;

  uint8_t highPin = pins[ledMap[index][0]];
  uint8_t lowPin  = pins[ledMap[index][1]];

  pinMode(highPin, OUTPUT);
  digitalWrite(highPin, HIGH);

  pinMode(lowPin, OUTPUT);
  digitalWrite(lowPin, LOW);
}

void goToSleep() {
  allLedsOff();
  ADCSRA &= ~(1 << ADEN);             // ADC kikapcsolása (< 0.5 uA fogyasztáshoz)
  set_sleep_mode(SLEEP_MODE_PWR_DOWN); // Mélyalvás

  cli();
  GIMSK |= (1 << INT0);               // Ébredés engedélyezése PB2 alacsony szintjére
  sleep_enable();
  sleep_bod_disable();
  sei();
  sleep_cpu();                        // Itt elalszik a chip

  // --- Gombnyomásra itt ébred fel ---
  sleep_disable();
  GIMSK &= ~(1 << INT0);              // Megszakítás tiltása futás alatt
  ADCSRA |= (1 << ADEN);
}

// Megvárja, amíg elengeded a gombot (pergésmentesítéssel)
void waitButtonRelease() {
  delay(50);
  while (digitalRead(BTN_PIN) == LOW) {
    delay(10);
  }
  delay(50);
}

void setup() {
  pinMode(BTN_PIN, INPUT_PULLUP);
  allLedsOff();
}

void loop() {
  goToSleep();          // Alvás a következő gombnyomásig
  waitButtonRelease();  // Megvárjuk, míg elengeded a bekapcsoló gombot

  bool running = true;
  uint8_t currentLed = 0;
  unsigned long lastStep = millis();

  while (running) {
    // Fényjáték léptetése 120 ms-onként
    if (millis() - lastStep >= 120) {
      lastStep = millis();
      lightLed(currentLed);
      currentLed = (currentLed + 1) % 12;
    }

    // Gomb figyelése a kikapcsoláshoz
    if (digitalRead(BTN_PIN) == LOW) {
      allLedsOff();
      waitButtonRelease(); // Megvárjuk az elengedést, különben azonnal újra felébredne!
      running = false;     // Kilép a ciklusból, és a loop() elején azonnal visszaalszik
    }
  }
}

