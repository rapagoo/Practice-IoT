volatile byte state = HIGH;
void isr(){
  digitalWrite(13, state);
  state = !state;
}

void setup() {
  // put your setup code here, to run once:
  pinMode(13, OUTPUT);
  attachInterrupt(0, isr, RISING);
}

void loop() {
  // put your main code here, to run repeatedly:

}
