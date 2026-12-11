#include "Sound.h"
#include "Config.h"

void soundInit() {
  pinMode(PIN_BUZZER, OUTPUT);
}

void playStartupPip() {
  tone(PIN_BUZZER, 2200, 50);
  delay(60);
  noTone(PIN_BUZZER);
}

void playOkSound() {
  tone(PIN_BUZZER, 1568, 70);  // G6
  delay(80);
  tone(PIN_BUZZER, 2093, 110); // C7
  delay(120);
  noTone(PIN_BUZZER);
}

void playSyncTick() {
  static bool toggle = false;
  int freq = toggle ? 2400 : 2700;
  toggle = !toggle;
  tone(PIN_BUZZER, freq, 6);
}

void playResultSound() {
  tone(PIN_BUZZER, 1047, 80);  // C6
  delay(90);
  tone(PIN_BUZZER, 1319, 80);  // E6
  delay(90);
  tone(PIN_BUZZER, 1568, 140); // G6
  delay(150);
  noTone(PIN_BUZZER);
}

void playErrorSound() {
  tone(PIN_BUZZER, 440, 180);  // A4
  delay(210);
  tone(PIN_BUZZER, 330, 320);  // E4
  delay(330);
  noTone(PIN_BUZZER);
}

void playSyncDone() {
  noTone(PIN_BUZZER);
  tone(PIN_BUZZER, 1319, 80);
  delay(90);
  tone(PIN_BUZZER, 1760, 140);
  delay(150);
  noTone(PIN_BUZZER);
}