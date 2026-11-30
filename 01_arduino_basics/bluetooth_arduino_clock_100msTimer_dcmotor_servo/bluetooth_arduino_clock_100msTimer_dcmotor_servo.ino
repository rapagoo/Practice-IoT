/*
  blue test: 
  http://www.kccistc.net/
  작성일 : 2024.03.22
  작성자 : IoT 임베디드 KSH
*/
#include <SoftwareSerial.h>
#include <Wire.h>
#include <DHT.h>
#include <MsTimer2.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>
LiquidCrystal_I2C lcd(0x27, 16, 2);

#define DEBUG
#define CDS_PIN A0
#define VAR_PIN A1
#define BUTTON_PIN 2
#define DHTPIN 4 
#define DCMOTOR 5
#define SERVO_PIN 6
#define LED_BUILTIN_PIN 13
#define LED_TEST_PIN 12

#define DHTTYPE DHT11
#define ARR_CNT 5
#define CMD_SIZE 60
char lcdLine1[17] = "Smart IoT By KSH";
char lcdLine2[17] = "";
char sendBuf[CMD_SIZE];
char recvId[10] = "HSR_SQL";  // SQL 저장 클라이이언트 ID
bool lastButton = LOW;        // 버튼의 이전 상태 저장
bool currentButton = HIGH;    // 버튼의 현재 상태 저장
bool ledOn = false;           // LED의 현재 상태 (on/off)
bool timerIsrFlag = false;
bool ms100timerFlag = false;
unsigned long secCount;
unsigned long myservoTime = 0;
int cds=0;
float humi;
float temp;
bool updateTimeFlag = false;

typedef struct {
  int year;
  int month;
  int day;
  int hour;
  int min;
  int sec;
} DATETIME;
DATETIME dateTime = { 26, 9, 23, 11, 10, 0 };
bool cdsFlag = false;
int getSensorTime;
DHT dht(DHTPIN, DHTTYPE);
SoftwareSerial BTSerial(10, 11); // RX ==>BT:TXD, TX ==> BT:RXD
Servo myservo;
int varValue;
int varValueold;

void setup()
{
#ifdef DEBUG
  Serial.begin(115200);
  Serial.println("setup() start!");
#endif
  lcd.init();
  lcd.backlight();
  lcdDisplay(0, 0, lcdLine1);
  lcdDisplay(0, 1, lcdLine2);
  pinMode(BUTTON_PIN,INPUT);
  pinMode(DCMOTOR, OUTPUT);           // dc motor 핀을 출력으로 설정
  pinMode(LED_BUILTIN_PIN, OUTPUT);
 
  BTSerial.begin(9600); // set the data rate for the SoftwareSerial port
  MsTimer2::set(100, timerIsr); // 100ms period
  MsTimer2::start();
  dht.begin();
  myservo.attach(SERVO_PIN); 
  myservo.write(0);
  myservoTime = secCount;
  updateTimeFlag = true;
}

void loop()
{
  if (BTSerial.available())
    bluetoothEvent();

  if (timerIsrFlag)   //1초마다 실행
  {
    timerIsrFlag = false;
    cds = map(analogRead(CDS_PIN), 50, 1000, 0, 100);
    humi = dht.readHumidity();
    temp = dht.readTemperature();

    sprintf(lcdLine2,"C:%d T:%d H:%d",cds,(int)temp,(int)humi);
#ifdef DEBUG
//    Serial.println(lcdLine2);
#endif
    
    lcdDisplay(0, 1, lcdLine2);
    if (myservo.attached() && myservoTime + 2 <= secCount) {
      myservo.detach();
    }
    if(getSensorTime != 0 && !(secCount % getSensorTime)) {
      char tempStr[5];
      char humiStr[5];
      dtostrf(humi, 4, 1, humiStr);  //50.0 4:전체자리수,1:소수이하 자리수
      dtostrf(temp, 4, 1, tempStr);  //25.1
      sprintf(sendBuf,"[%s]SENSOR@%d@%s@%s\r\n",recvId,cds,tempStr,humiStr);
      BTSerial.write(sendBuf);   
    }    
    
    if ((cds >= 50) && cdsFlag)
    {
      cdsFlag = false;
//      sprintf(sendBuf, "[%s]CDS@%d\n", recvId, cds);
      sprintf(sendBuf, "[%s]%s@%s\n", "HSR_ARD","LAMP" ,"OFF");
      BTSerial.write(sendBuf, strlen(sendBuf));
    } 
    else if ((cds < 50) && !cdsFlag)
    {
      cdsFlag = true;
//      sprintf(sendBuf, "[%s]CDS@%d\n", recvId, cds);
      sprintf(sendBuf, "[%s]%s@%s\n", "HSR_ARD","LAMP" ,"ON");
      BTSerial.write(sendBuf, strlen(sendBuf));
    }
    sprintf(lcdLine1, "%02d.%02d  %02d:%02d:%02d", dateTime.month, dateTime.day, dateTime.hour, dateTime.min, dateTime.sec);
    lcdDisplay(0, 0, lcdLine1);
    if (updateTimeFlag) {
      BTSerial.write("[GETTIME]\n",strlen("[GETTIME]\n"));
      updateTimeFlag = false;
    }
  }
  currentButton = debounce(lastButton);   // 디바운싱된 버튼 상태 읽기
  if (lastButton == HIGH && currentButton == LOW)  // 버튼을 누르면...
  {
    ledOn = !ledOn;       // LED 상태 값 반전
    digitalWrite(LED_BUILTIN_PIN, ledOn);     // LED 상태 변경
    sprintf(sendBuf, "[%s]BUTTON@%s\n", recvId, ledOn ? "ON" : "OFF");
    BTSerial.write(sendBuf);
#ifdef DEBUG
    Serial.println(sendBuf);
#endif
  }
  lastButton = currentButton;     // 이전 버튼 상태를 현재 버튼 상태로 설정

#ifdef DEBUG
  if (Serial.available())
    BTSerial.write(Serial.read());
#endif
 varValue=analogRead(A1);
 if(ms100timerFlag && (abs(varValue-varValueold) > 20))
  {
//    Serial.print("VAR:");
//    Serial.println(varValue);
    varValueold = varValue;
    int varmap = map(varValue,0,1023,0,100);
    Serial.print("VAR:");
    Serial.println(varmap);
    sprintf(sendBuf, "[%s]%s@%d\n", "HSR_ARD", "MOTOR",varmap);
    BTSerial.write(sendBuf);
    ms100timerFlag = false;
  }
}
void bluetoothEvent()
{
  int i = 0;
  char * pToken;
  char * pArray[ARR_CNT] = {0};
  char recvBuf[CMD_SIZE] = {0};
  int len = BTSerial.readBytesUntil('\n', recvBuf, sizeof(recvBuf) - 1);

#ifdef DEBUG
  Serial.print("Recv : ");
  Serial.println(recvBuf);
#endif

  pToken = strtok(recvBuf, "[@]");
  while (pToken != NULL)
  {
    pArray[i] =  pToken;
    if (++i >= ARR_CNT)
      break;
    pToken = strtok(NULL, "[@]");
  }
  //recvBuf : [XXX_BTM]LED@ON
  //pArray[0] = "XXX_LIN"   : 송신자 ID
  //pArray[1] = "LED"
  //pArray[2] = "ON"
  //pArray[3] = 0x0
  if ((strlen(pArray[1]) + strlen(pArray[2])) < 16)
  {
    sprintf(lcdLine2, "%s %s", pArray[1], pArray[2]);
    lcdDisplay(0, 1, lcdLine2);
  }
 // if (!strcmp(pArray[0], "KSH_ARD")) {
 //   return ;
 // }
  if (!strcmp(pArray[1], "LAMP")) {
    if (!strcmp(pArray[2], "ON")) {
      digitalWrite(LED_BUILTIN_PIN, HIGH);
    }
    else if (!strcmp(pArray[2], "OFF")) {
      digitalWrite(LED_BUILTIN_PIN, LOW);
    }
//    sprintf(sendBuf, "[%s]%s@%s\n", pArray[0], pArray[1], pArray[2]);
    sprintf(sendBuf, "[HSR_SQL]SETDB@%s@%s@%s\n",pArray[1],pArray[2],pArray[0]);
}
else if (!strcmp(pArray[1], "PLUG")) {
  if (!strcmp(pArray[2], "ON")) {
    digitalWrite(LED_TEST_PIN, HIGH);
  } else if (!strcmp(pArray[2], "OFF")) {
    digitalWrite(LED_TEST_PIN, LOW);
  }
  sprintf(sendBuf, "[HSR_SQL]SETDB@%s@%s@%s\n", pArray[1], pArray[2], pArray[0]);
}
  else if(!strcmp(pArray[1],"GETSENSOR"))
  {
    if(pArray[2] == NULL){
      getSensorTime = 0;
    }else {
      getSensorTime = atoi(pArray[2]);
      strcpy(recvId,pArray[0]);
    }
    sprintf(sendBuf,"[%s]SENSOR@%d@%d@%d\n",pArray[0],cds,(int)temp,(int)humi);
  } 
  else if(!strncmp(pArray[1], "MOTOR", 5)   )  {
    int pwm = atoi(pArray[2]);
    pwm = map(pwm,0,100,0,255);
    pwm = constrain(pwm,0,255);
    analogWrite(DCMOTOR,pwm);
    if(!strcmp(pArray[0], "HSR_ARD"))
      return;
    sprintf(sendBuf, "[%s]%s@%s\n", pArray[0], pArray[1], pArray[2]);
  }
  else if(!strncmp(pArray[1], "SERVO", 5))  {
    int degree = atoi(pArray[2]);
    myservo.attach(SERVO_PIN);
      myservo.write(degree);
    myservoTime = secCount;  
    sprintf(sendBuf, "[%s]%s@%s\n", pArray[0], pArray[1], pArray[2]);
  }
  else if (!strcmp(pArray[0], "GETTIME")) {  //GETTIME
    dateTime.year = (pArray[1][0] - 0x30) * 10 + pArray[1][1] - 0x30;
    dateTime.month = (pArray[1][3] - 0x30) * 10 + pArray[1][4] - 0x30;
    dateTime.day = (pArray[1][6] - 0x30) * 10 + pArray[1][7] - 0x30;
    dateTime.hour = (pArray[1][9] - 0x30) * 10 + pArray[1][10] - 0x30;
    dateTime.min = (pArray[1][12] - 0x30) * 10 + pArray[1][13] - 0x30;
    dateTime.sec = (pArray[1][15] - 0x30) * 10 + pArray[1][16] - 0x30;
#ifdef DEBUG
//    sprintf(sendBuf,"\nTime %02d.%02d.%02d %02d:%02d:%02d\n\r",dateTime.year,dateTime.month,dateTime.day,dateTime.hour,dateTime.min,dateTime.sec );
//    Serial.println(sendBuf);
#endif
    return;
  }
  else if (!strncmp(pArray[1], " New", 4)) // New Connected
  {
    return ;
  }
  else if (!strncmp(pArray[1], " Alr", 4)) //Already logged
  {
    return ;
  }
  else 
  { 
    return;
  }

#ifdef DEBUG
  Serial.print("Send : ");
  Serial.print(sendBuf);
#endif
  BTSerial.write(sendBuf);
}
void timerIsr()   //100ms
{
  static unsigned long ms100Cnt = 0;
  ms100Cnt++;
  ms100timerFlag = true;
  if(!(ms100Cnt%10))  //1초 마다
  {
    timerIsrFlag = true;
    secCount++;
    clock_calc(&dateTime);
    if(ms100Cnt == 4294967290)
      ms100Cnt = 0;
  }
}
void clock_calc(DATETIME *dateTime) {
  dateTime->sec++;  // increment second
  if (dateTime->sec >= 60)  // if second = 60, second = 0
  {
    dateTime->sec = 0;
    dateTime->min++;

    if (dateTime->min >= 60)  // if minute = 60, minute = 0
    {
      dateTime->min = 0;
      dateTime->hour++;  // increment hour
      if (dateTime->hour == 24) {
        dateTime->hour = 0;
        updateTimeFlag = true;
      }
    }
  }
}
void lcdDisplay(int x, int y, char * str)
{
  int len = 16 - strlen(str);
  lcd.setCursor(x, y);
  lcd.print(str);
  for (int i = len; i > 0; i--)
    lcd.write(' ');
}
boolean debounce(boolean last)
{
  boolean current = digitalRead(BUTTON_PIN);  // 버튼 상태 읽기
  if (last != current)      // 이전 상태와 현재 상태가 다르면...
  {
    delay(5);         // 5ms 대기
    current = digitalRead(BUTTON_PIN);  // 버튼 상태 다시 읽기
  }
  return current;       // 버튼의 현재 상태 반환
}
