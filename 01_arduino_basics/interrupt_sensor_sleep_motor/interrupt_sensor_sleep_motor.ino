#include "LowPower.h"  //Low-Power by Rocket Scream Electronics
volatile byte state = HIGH;
int motor = 10;
int cnt = 0;
void isr() {
  digitalWrite(13, state);
  Serial.println("isr");
  Serial.flush();
  state = !state;
  if(state)
    analogWrite(motor, 128);
  else
    analogWrite(motor, 0);
}
void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  pinMode(13, OUTPUT);

  attachInterrupt(digitalPinToInterrupt(2), isr, RISING);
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
//  LowPower.powerDown(SLEEP_FOREVER, ADC_OFF, BOD_OFF);
// 시리얼 수신(USART0)과 타이머0(delay용), 타이머2(pwm, 9번,10번핀) 켜두고 idle 상태 진입
  LowPower.idle(SLEEP_FOREVER, ADC_OFF, TIMER2_OFF, TIMER1_ON, TIMER0_OFF,
                SPI_OFF, USART0_ON, TWI_OFF);

}
