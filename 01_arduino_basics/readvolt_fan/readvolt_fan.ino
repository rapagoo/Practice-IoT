/*
  AnalogReadSerial

  Reads an analog input on pin 0, prints the result to the Serial Monitor.
  Graphical representation is available using Serial Plotter (Tools > Serial Plotter menu).
  Attach the center pin of a potentiometer to pin A0, and the outside pins to +5V and ground.

  This example code is in the public domain.

  https://docs.arduino.cc/built-in-examples/basics/AnalogReadSerial/
*/
int led = 9;
int fan = 10;
int prevValue = 0;

// the setup routine runs once when you press reset:
void setup() {
  // initialize serial communication at 9600 bits per second:
  pinMode(led, OUTPUT);
  pinMode(fan, OUTPUT);
  Serial.begin(115200);
}

// the loop routine runs over and over again forever:
void loop() {
  // read the input on analog pin 0:
  int sensorValue = analogRead(A0);
  if((abs(prevValue - sensorValue) > 20)) {  
    float volt = 5 / 1024.0 * sensorValue;
    int power = map(sensorValue, 0, 1023, 0, 255);

    char voltStr[6];
    dtostrf(volt, 5, 3, voltStr);
    sprintf(buff, "adc:%d, volt:%s, pwm:%d", sensorValue, voltStr, power);
    Serial.println(buff);
    prevValue = sensorValue;
  } 
}
