/*
  AnalogReadSerial

  Reads an analog input on pin 0, prints the result to the Serial Monitor.
  Graphical representation is available using Serial Plotter (Tools > Serial Plotter menu).
  Attach the center pin of a potentiometer to pin A0, and the outside pins to +5V and ground.

  This example code is in the public domain.

  https://docs.arduino.cc/built-in-examples/basics/AnalogReadSerial/
*/

int led = 9;         // the PWM pin the LED is attached to
int motor = 10;
int prevSensorValue=0;
// the setup routine runs once when you press reset:
void setup() {
  // initialize serial communication at 9600 bits per second:
  Serial.begin(115200);
}

// the loop routine runs over and over again forever:
void loop() {
  char buff[40];
  // read the input on analog pin 0:
  int sensorValue = analogRead(A0);
  // print out the value you read:
//  int sensor = sensorValue - prevSensorValue;
  if(abs(sensorValue - prevSensorValue)>15)
  {
//    Serial.print("adc : ");
//    Serial.print(sensorValue);
//    Serial.print(", volt : ");
    float volt = 5/1024.0 * sensorValue;
//    Serial.print(volt,3);
    int pwm = map(sensorValue,0,1023,0,255);
//    analogWrite(led,pwm);
//    analogWrite(motor,pwm);
//    Serial.print(", pwm : ");
//    Serial.println(pwm);
   
    char voltStr[6];
    dtostrf(volt,5,3,voltStr);
    sprintf(buff,"adc:%d,volt:%s,pwm:%d",sensorValue,voltStr,pwm);
//    sprintf(buff,"adc:%d,volt:%f,pwm:%d",sensorValue,volt,pwm);
    Serial.println(buff);

    prevSensorValue = sensorValue;
//  delay(10);  // delay in between reads for stability 
  }
}
