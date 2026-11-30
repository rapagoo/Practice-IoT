/*
  Fade

  This example shows how to fade an LED on pin 9 using the analogWrite()
  function.

  The analogWrite() function uses PWM, so if you want to change the pin you're
  using, be sure to use another PWM capable pin. On most Arduino, the PWM pins
  are identified with a "~" sign, like ~3, ~5, ~6, ~9, ~10 and ~11.

  This example code is in the public domain.

  https://docs.arduino.cc/built-in-examples/basics/Fade/
*/
char data[4] ={0};
int led = 9;         // the PWM pin the LED is attached to
int fan = 10;
int power = 0;  // how bright the LED is
 int power_255 = 0;

// the setup routine runs once when you press reset:
void setup() {
  pinMode(led, OUTPUT);
  pinMode(fan, OUTPUT);
  Serial.begin(115200);
}

// the loop routine runs over and over again forever:
void loop() {
  if(Serial.available() >= 3)
  {
  int bytesRead = Serial.readBytes(data, 3);
  data[bytesRead] = '\0';
  Serial.println(data);
  power = atoi(data);
  power_255 = power * 255 / 100;
  Serial.println(power_255);
  }
  analogWrite(led, power_255);
  analogWrite(fan, power_255);

  delay(30);
}
