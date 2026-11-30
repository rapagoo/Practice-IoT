#define LED 12

void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  Serial.println("Start\n");
  pinMode(LED, OUTPUT);
}

void loop() {
  // put your main code here, to run repeatedly:
  if(Serial.available())
  {
    char ch = Serial.read();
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
