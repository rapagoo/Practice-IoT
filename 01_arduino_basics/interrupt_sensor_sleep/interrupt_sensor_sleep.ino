#include "LowPower.h"  //Low-Power by Rocket Scream Electronics
volatile byte state = HIGH;
int cnt = 0;
void isr() {
  digitalWrite(13, state);
  Serial.println("isr");
  state = !state;
  Serial.flush();
}
void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  pinMode(13, OUTPUT);
  attachInterrupt(0, isr, CHANGE);
}

void loop() {
  // put your main code here, to run repeatedly:
  Serial.println(cnt++);
  Serial.flush();
  /*
    LowPower.powerDown(시간, ADC설정, BOD설정)
    - SLEEP_8S: 8초 동안 수면 (15MS, 30MS, 60MS, 120MS, 250MS, 500MS, 1S, 2S, 4S, 8S, FOREVER 가능)
    - ADC_OFF: ADC를 꺼서 추가 전력 절약
    - BOD_OFF: BOD를 꺼서 추가 전력 절약
  */
  LowPower.powerDown(SLEEP_FOREVER, ADC_OFF, BOD_OFF);
}
