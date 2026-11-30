/*
WiFiEsp test: ClientTest
http://www.kccistc.net/
작성일 : 2026.03.17 
작성자 : AIoT 임베디드 KSH
*/
//#define DEBUG_WIFI
#define DEBUG
#define AP_SSID "YOUR_SSID"
#define AP_PASS "YOUR_PASSWORD"
#define SERVER_NAME "10.10.16.90"
#define SERVER_PORT 5000  
#define LOGID "HSR_ARD"
#define PASSWD "PASSWD"

#define BUTTON_PIN 2       // 버튼은 2./sq  번 핀에 연결
#define DHT_PIN 4 //dht11
#define WIFIRX 6  //6:RX-->ESP8266 TX
#define WIFITX 7  //7:TX -->ESP8266 RX
#define MOTOR_PIN 11
#define LED_TEST_PIN 12
#define LED_BUILTIN_PIN 13
#define CDS_PIN A0
#define VAR_PIN A1

#define CMD_SIZE 50
#define ARR_CNT 5
#define DHTTYPE DHT11  //dht11

#include "WiFiEsp.h"
#include "SoftwareSerial.h"
#include <TimerOne.h>
#include <DHT.h>


char sendBuf[CMD_SIZE];
bool timerIsrFlag = false;

unsigned long secCount;
int sensorTime;
int cds;
float humi;
float temp;
boolean lastButton = LOW;     // 버튼의 이전 상태 저장
boolean currentButton = LOW;    // 버튼의 현재 상태 저장
boolean ledOn = false;      // LED의 현재 상태 (on/off)
int VarValuePre;
int varValue;

SoftwareSerial wifiSerial(WIFIRX, WIFITX);
WiFiEspClient client;
DHT dht(DHT_PIN, DHTTYPE);
char recvId[10]="HSR_LIN";
void setup() {
  // put your setup code here, to run once:
  pinMode(MOTOR_PIN, OUTPUT);         //D11
  pinMode(LED_TEST_PIN, OUTPUT);     //D12
  pinMode(LED_BUILTIN_PIN, OUTPUT);  //D13
  pinMode(CDS_PIN,INPUT);            //A0 CDS
  Serial.begin(115200);              //DEBUG
  wifi_Setup();
  Timer1.initialize(1000000);         //1000000uS ==> 1Sec
  Timer1.attachInterrupt(timerIsr);  // timerIsr to run every 1 seconds
  dht.begin();
}

void loop() {
  // put your main code here, to run repeatedly:
  if (client.available()) {
    socketEvent();
  }
  if (timerIsrFlag) {   //1초에 한번씩만 실행
    timerIsrFlag = false;
    if (!(secCount % 5)) {  //5초에 한번씩만 실행
      if (!client.connected()) {
        server_Connect();
      }
      cds = analogRead(CDS_PIN);
      cds = map(cds,0,1023,0,100);
      humi = dht.readHumidity();
      temp = dht.readTemperature();
  #ifdef DEBUG
      Serial.print("cds : ");
      Serial.print(cds);
      Serial.print(", temp : ");
      Serial.print(temp);
      Serial.print(", humi : ");
      Serial.println(humi);
  #endif
    }
    if(sensorTime != 0 && !(secCount % sensorTime))
    {
      char tempStr[5];
      char humiStr[5];
      dtostrf(humi, 4, 1, humiStr);  //50.0   4:전체자리수,1:소수이하 자리수
      dtostrf(temp, 4, 1, tempStr);  //25.1
//      sprintf(sendBuf,"[%s]SENSOR@%d@%s@%s\n","KSH_SQL",cds,tempStr,humiStr);   
      sprintf(sendBuf,"[%s]SENSOR@%d@%s@%s\n",recvId,cds,tempStr,humiStr);   
  //      Serial.println(sendBuf);
      client.write(sendBuf, strlen(sendBuf));
      client.flush();
    }
  }
  varValue = analogRead(VAR_PIN);
  varValue = map(varValue,0,1023,0,100);
  if(abs(varValue-VarValuePre)>8)
  {
    VarValuePre = varValue;
    sprintf(sendBuf,"[%s]MOTOR@%d\n","KSH_ARD",varValue);
    client.write(sendBuf, strlen(sendBuf));
  }
  currentButton = debounce(lastButton);   // 디바운싱된 버튼 상태 읽기
  if (lastButton == HIGH && currentButton == LOW)  // 버튼을 누르면...
  {
    ledOn = !ledOn;       // LED 상태 값 반전
    digitalWrite(LED_BUILTIN_PIN, ledOn);     // LED 상태 변경
//    sprintf(sendBuf, "[%s]LAMP%s\n", recvId, ledOn ? "ON" : "OFF");
    sprintf(sendBuf, "[HM_CON]LAMP%s\n", ledOn ? "ON" : "OFF");
    client.write(sendBuf, strlen(sendBuf));
#ifdef DEBUG
    Serial.println(sendBuf);
#endif
  }
  lastButton = currentButton;     // 이전 버튼 상태를 현재 버튼 상태로 설정 
}
void socketEvent() {
  int i = 0;
  char* pToken;
  char* pArray[ARR_CNT] = { 0 };
  char recvBuf[CMD_SIZE] = { 0 };
  int len;

  len = client.readBytesUntil('\n', recvBuf, CMD_SIZE);
  //  recvBuf[len] = '\0';
  client.flush();
#ifdef DEBUG
  Serial.print("recv : ");
  Serial.print(recvBuf);
#endif
  pToken = strtok(recvBuf, "[@]");
  while (pToken != NULL) {
    pArray[i] = pToken;
    if (++i >= ARR_CNT)
      break;
    pToken = strtok(NULL, "[@]");
  }
  if (!strncmp(pArray[1], " New connected", 4))  // New Connected
  {
    Serial.write('\n');
    return;
  } else if (!strncmp(pArray[1], " Alr", 4))  //Already logged
  {
    Serial.write('\n');
    client.stop();
    server_Connect();
    return;
  } else if (!strcmp(pArray[1], "PLUG")) {
    if (!strcmp(pArray[2], "ON")) {
      digitalWrite(LED_BUILTIN_PIN, HIGH);
    } else if (!strcmp(pArray[2], "OFF")) {
      digitalWrite(LED_BUILTIN_PIN, LOW);
    }
//    sprintf(sendBuf, "[%s]%s@%s\n", pArray[0], pArray[1], pArray[2]);
    sprintf(sendBuf, "[%s]SETDB@%s@%s@%s\n", "HSR_SQL", pArray[1], pArray[2],pArray[0]);
  } else if (!strcmp(pArray[1], "LAMP")) {
    if (!strcmp(pArray[2], "ON")) {
      digitalWrite(LED_TEST_PIN, HIGH);
    } else if (!strcmp(pArray[2], "OFF")) {
      digitalWrite(LED_TEST_PIN, LOW);
    }
//    sprintf(sendBuf, "[%s]%s@%s\n", pArray[0], pArray[1], pArray[2]);
    sprintf(sendBuf, "[%s]SETDB@%s@%s@%s\n", "HSR_SQL", pArray[1], pArray[2],pArray[0]);
  } else if (!strcmp(pArray[1], "GETSTATE")) {
    if (!strcmp(pArray[2], "DEV")) {
      sprintf(sendBuf, "[%s]DEV@%s@%s\n", pArray[0], digitalRead(LED_BUILTIN_PIN) ? "ON" : "OFF", digitalRead(LED_TEST_PIN) ? "ON" : "OFF");
    }
  }
  else if (!strcmp(pArray[1], "MOTOR")) {
    int pwm = atoi(pArray[2]);
    pwm = map(pwm,0,100,0,255);
    analogWrite(MOTOR_PIN, pwm);
    sprintf(sendBuf, "[%s]%s@%s\n", pArray[0], pArray[1], pArray[2]);
  }
  else if (!strcmp(pArray[1], "GETSENSOR")) {
    sensorTime = atoi(pArray[2]);
    strcpy(recvId,pArray[0]);
    sprintf(sendBuf, "[%s]%s@%s\n", pArray[0], pArray[1], pArray[2]);
  }
  else
    return;
  client.write(sendBuf, strlen(sendBuf));
  client.flush();

#ifdef DEBUG
  Serial.print(", send : ");
  Serial.print(sendBuf);
#endif
}
void timerIsr() {
  //  digitalWrite(LED_BUILTIN_PIN,!digitalRead(LED_BUILTIN_PIN));
  timerIsrFlag = true;
  secCount++;
}
void wifi_Setup() {
  wifiSerial.begin(38400);
  wifi_Init();
  server_Connect();
}
void wifi_Init() {
  do {
    WiFi.init(&wifiSerial);
    if (WiFi.status() == WL_NO_SHIELD) {
#ifdef DEBUG_WIFI
      Serial.println("WiFi shield not present");
#endif
    } else
      break;
  } while (1);

#ifdef DEBUG_WIFI
  Serial.print("Attempting to connect to WPA SSID: ");
  Serial.println(AP_SSID);
#endif
  while (WiFi.begin(AP_SSID, AP_PASS) != WL_CONNECTED) {
#ifdef DEBUG_WIFI
    Serial.print("Attempting to connect to WPA SSID: ");
    Serial.println(AP_SSID);
#endif
  }
#ifdef DEBUG_WIFI
  Serial.println("You're connected to the network");
  printWifiStatus();
#endif
}
int server_Connect() {
#ifdef DEBUG_WIFI
  Serial.println("Starting connection to server...");
#endif

  if (client.connect(SERVER_NAME, SERVER_PORT)) {
#ifdef DEBUG_WIFI
    Serial.println("Connected to server");
#endif
    client.print("[" LOGID ":" PASSWD "]");
  } else {
#ifdef DEBUG_WIFI
    Serial.println("server connection failure");
#endif
  }
}
void printWifiStatus() {
  // print the SSID of the network you're attached to
  Serial.print("SSID: ");
  Serial.println(WiFi.SSID());

  // print your WiFi shield's IP address
  IPAddress ip = WiFi.localIP();
  Serial.print("IP Address: ");
  Serial.println(ip);

  // print the received signal strength
  long rssi = WiFi.RSSI();
  Serial.print("Signal strength (RSSI):");
  Serial.print(rssi);
  Serial.println(" dBm");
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