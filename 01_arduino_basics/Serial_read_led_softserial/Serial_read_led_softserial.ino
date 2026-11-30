#include <SoftwareSerial.h>
#define LED 12

SoftwareSerial testSerial(4, 5); //RX, TX
void setup() {
  // put your setup code here, to run once:
  Serial.begin(38400);
  testSerial.begin(38400);
  Serial.println("Start\n");
  pinMode(LED, OUTPUT);
}

void loop() {
  // put your main code here, to run repeatedly:
  if(Serial.available())
  {
    char ch = Serial.read();
    testSerial.write(ch);
    // if(ch == '1')
    // {
    //   digitalWrite(LED, HIGH);
    //   Serial.print("led on\n");
    // }
    // else if(ch == '0')
    // {
    //   digitalWrite(LED, LOW);
    //   Serial.print("led off\n");
    // }
  }
  if(testSerial.available())
  {
    char ch = testSerial.read();
    if(ch == '1')
    {
      digitalWrite(LED, HIGH);
      Serial.print("led on\n");
    }
    else if(ch == '0')
    {
      digitalWrite(LED, LOW);
      Serial.print("led off\n");
    }
  }
}
