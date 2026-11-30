# Practice-IoT

온디바이스AI SW개발 과정의 **IoT 실습 코드**입니다. (2026.09)

Arduino와 STM32에 센서·액추에이터를 붙이고, 블루투스(HC-06)와 Wi-Fi(ESP8266)로 수업용 IoT 소켓 서버에 접속해 메시지를 주고받았습니다. 센서 값은 서버를 거쳐 MySQL에 저장되고, 이후 [Practice-Qt](https://github.com/rapagoo/Practice-Qt)의 차트·DB 탭에서 같은 메시지 형식으로 읽었습니다.

- 보드: Arduino Uno, STM32 NUCLEO-F411RE, ESP8266(AT 명령), HC-06
- 센서·장치: DHT11, CDS(조도), 가변저항, 버튼, LED, DC 모터·팬, 서보, RGB LED, I2C 문자 LCD
- 환경: Arduino IDE, STM32CubeIDE, PlatformIO
- 메시지 형식: 로그인 `[ID:PW]`, 이후 `[받는ID]명령@값`
  - 센서 값 응답: `[요청한ID]SENSOR@조도@온도@습도` (Qt 차트 탭이 받아 그림)
  - DB 저장 요청: `[HSR_SQL]SETDB@...` (DB 담당 클라이언트가 받아 MariaDB에 저장)

> KCCI 수업 실습을 따라 작성한 코드가 바탕입니다. Wi-Fi 이름과 비밀번호는 `YOUR_SSID` / `YOUR_PASSWORD`로 바꿔 두었습니다. Arduino 외부 라이브러리는 넣지 않았습니다. 강사 배포 코드는 `reference/`에 따로 두었고, IoT 서버는 [Practice-Linux](https://github.com/rapagoo/Practice-Linux)의 `reference/iot_socket`에 있습니다.

## 필요한 Arduino 라이브러리

Arduino IDE의 라이브러리 매니저에서 설치합니다. 버전은 실습할 때 쓴 것입니다.

| 라이브러리 | 버전 | 쓰는 곳 |
|---|---|---|
| WiFiEsp (bportaluri) | 2.2.2 | `02_arduino_wifi` 전체 |
| DHT sensor library (Adafruit) + Adafruit Unified Sensor | 1.4.7 / 1.1.15 | `wifi_client_v2`~`v4`, 블루투스 시계 |
| TimerOne | 1.1.1 | `wifi_client_v2`~`v4` (주기 타이머) |
| MsTimer2 | 1.1 | `bluetooth_arduino_clock_100msTimer_dcmotor_servo` |
| Low-Power (Rocket Scream) | 1.81 | `interrupt_sensor_sleep*` |
| LiquidCrystal_I2C | 2.0.0 | 블루투스 시계 (I2C 문자 LCD) |

`SoftwareSerial`, `Servo`, `Wire`는 Arduino IDE에 기본으로 들어 있습니다.

## 실습 목록

| 폴더 | 내용 | 핵심 개념 |
|---|---|---|
| [01_arduino_basics](01_arduino_basics) | LED 깜빡이기(`delay` → `millis`), 시리얼로 LED 제어, PWM 밝기·모터 속도, 가변저항으로 팬 제어, 버튼 카운터(풀업), 인터럽트 + 슬립 모드, HC-06 블루투스, 100ms 타이머 시계 + DC 모터·서보 | `millis()` 논블로킹, `analogWrite`, `attachInterrupt`, Low-Power, `SoftwareSerial`, MsTimer2 |
| [02_arduino_wifi](02_arduino_wifi) | ESP8266으로 웹 요청 → 서버 로그인(v1) → 원격 LED 제어(v2) → 가변저항·모터(v3) → 조명·플러그 상태와 DHT11 값을 서버로 보내 MySQL 저장(v4) | WiFiEsp, TCP 클라이언트, 메시지 파싱 |
| [03_stm32_iot](03_stm32_iot) | 같은 흐름을 STM32 HAL로: ADC 2채널(인터럽트·DMA) + LCD, HC-06 블루투스 메시지, DHT11·CDS 값을 DB로, ESP8266 AT 명령으로 Wi-Fi 접속, 서보(TIM4 PWM)·RGB LED(TIM3 PWM) 원격 제어 | `HAL_UART_Receive_IT`, `HAL_ADC_Start_DMA`, `HAL_TIM_PWM_Start`, AT 명령 |
| [04_platformio](04_platformio) | VS Code + PlatformIO로 Arduino Uno 빌드 | `platformio.ini` |

### 02_arduino_wifi 단계

| 폴더 | 추가된 것 |
|---|---|
| `WebClient` | WiFiEsp 예제로 ESP8266 연결 확인 |
| `wifi_client_v1_idpass` | 서버에 `[ID:PW]`로 로그인 |
| `wifi_client_v2_led` / `_custom` | 서버 메시지로 LED 켜고 끄기, 응답 보내기 |
| `wifi_client_v3_led_var_motor` | 가변저항 값 보고, 모터 속도 원격 제어 |
| `wifi_client_v4_lamp_plug_mysql` | 버튼으로 조명·플러그 상태 바꾸기, DHT11 값을 주기적으로 보내 DB에 쌓기 |

### 03_stm32_iot 프로젝트

STM32 프로젝트는 직접 작성한 파일(`main.c`, `clcd.c`, `dht.c`, `esp.c`, 인터럽트 핸들러)과 CubeMX 설정 파일(`.ioc`)만 넣었습니다. `.ioc`를 CubeIDE에서 열어 코드를 생성하면 HAL 드라이버가 다시 만들어지고, `USER CODE` 영역은 그대로 남습니다.

| 프로젝트 | 내용 |
|---|---|
| `ledkey_test` | 보드 기본 입출력, UART printf |
| `adc1_ch0_ch1_clcd_Interrupt_DMA` | ADC 2채널을 인터럽트 → DMA로 읽어 문자 LCD에 표시 |
| `tim4_pwm1_button_servo_ksh` | 버튼으로 서보 각도 바꾸기 (TIM4 PWM) |
| `nucleo_f411re_uart2_printf_uart6_bt` | UART6에 HC-06 연결, 서버 메시지 수신·파싱 |
| `..._bt_i2clcd` | I2C LCD와 DHT11 추가 |
| `..._bt_i2clcd_cds_var_db` | CDS·가변저항을 ADC DMA로 읽어 DB 저장용 메시지로 전송 |
| `nucleo_f411re_uart2_printf_uart6_wifi` | ESP8266 AT 명령으로 AP 접속 → TCP 서버 로그인 |
| `..._wifi_clcd_dht11_tim4pwm1_servo_tim3rgbLed` | Wi-Fi + LCD + DHT11 + 서보 + RGB LED 종합 |

### reference: 강사 제공 코드

| 폴더 | 내용 |
|---|---|
| [reference/maria_db_web](reference/maria_db_web) | MariaDB `iotdb.sensor` 테이블을 읽어 표(`sensorTable.php`)와 Google Charts 선 그래프(`sensorGraph.php`)로 보여 주는 PHP 페이지. DB 비밀번호는 `YOUR_DB_PASSWORD`로 바꿔 두었습니다 |

## 배운 점

- **같은 기능을 Arduino와 STM32로 두 번 만들었다:** Arduino 라이브러리 한 줄(`WiFi.begin`)이 STM32에서는 AT 명령을 보내고 응답 문자열을 기다리는 코드였다는 것을 직접 짜면서 알게 됐습니다.
- **`delay()`를 없애야 여러 일을 동시에 한다:** LED 깜빡임, 센서 주기 전송, 서버 메시지 수신을 한 루프에서 처리하려면 `millis()`나 타이머 인터럽트로 시간을 나눠야 했습니다.
- **메시지 형식을 정해 두니 장치가 늘어도 붙이기 쉬웠다:** `[ID]명령@값` 하나로 Arduino, STM32, Linux, Qt 클라이언트가 같은 서버에서 서로 명령을 주고받았습니다.
