#define KEY 2
#define LED 12

int cnt = 0;
bool ledState = false;
bool preKey = false;

void setup() {
  // put your setup code here, to run once:

  pinMode(KEY,INPUT_PULLUP);
  pinMode(LED,OUTPUT);
  Serial.begin(115200);
}

void loop() {
  // put your main code here, to run repeatedly:

  int key = digitalRead(KEY);

  if(key != preKey)
  {
    if(!key)   //on되는 시점
    {
      ledState = !ledState;
      digitalWrite(LED,ledState);
      cnt++;
      Serial.println(cnt);
    }
    preKey = key;
  }
}
