# Rosbot (Arduino UNO 호환) + 라즈베리파이 개발 가이드

## 보드 사양

| 항목 | 사양 |
|------|------|
| 주제어 MCU | MEGA328P (Arduino UNO 완전 호환) |
| USB 시리얼 칩 | CH340 |
| USB 전원 | Micro USB 5V |
| 외부 전원 | 6~12V |
| Digital I/O | 2, 3, 4, 7, 8, 11, 12, 13 |
| Analog I/O | A0~A5 |
| DC 모터 | 4채널 |
| 스테퍼 모터 | 2채널 |
| 서보 모터 | 10채널 |
| 확장 인터페이스 | I2C, 라즈베리파이 핀헤더, WiFi/블루투스 |
| 크기 | 58mm x 58mm |

---

## 연결 확인

### USB 케이블 주의사항

- 반드시 **데이터 전송 가능한 Micro USB 케이블** 사용 (충전 전용 케이블은 인식 불가)

### 보드 인식 확인

```bash
lsusb | grep 1a86
```

정상 인식 시 출력:
```
Bus 001 Device 004: ID 1a86:7523 QinHeng Electronics CH340 serial converter
```

시리얼 포트 확인:
```bash
ls /dev/ttyUSB*
# 결과: /dev/ttyUSB0
```

---

## 환경 설정

### dialout 그룹 권한 확인 (최초 1회)

```bash
groups pi | grep dialout
```

권한이 없을 경우:
```bash
sudo usermod -a -G dialout pi
# 이후 재로그인 필요
```

---

## 개발 방법

### 방법 A — arduino-cli (권장)

#### 설치

```bash
curl -fsSL https://raw.githubusercontent.com/arduino/arduino-cli/master/install.sh | sh
sudo mv ~/bin/arduino-cli /usr/local/bin/
```

#### 초기 설정

```bash
arduino-cli config init
arduino-cli core update-index
arduino-cli core install arduino:avr
```

#### 스케치 생성 및 업로드

```bash
# 새 스케치 생성
arduino-cli sketch new MySketch

# 컴파일
arduino-cli compile --fqbn arduino:avr:uno MySketch/

# 업로드
arduino-cli upload -p /dev/ttyUSB0 --fqbn arduino:avr:uno MySketch/
```

#### LED Blink 예제 (동작 확인용)

`MySketch/MySketch.ino`:
```cpp
void setup() {
  pinMode(13, OUTPUT);
}

void loop() {
  digitalWrite(13, HIGH);
  delay(1000);
  digitalWrite(13, LOW);
  delay(1000);
}
```

보드의 LED가 1초 간격으로 깜빡이면 정상 동작.

---

#### 시리얼 모니터

**테스트 스케치** (`SerialTest/SerialTest.ino`):
```cpp
void setup() {
  Serial.begin(9600);
  Serial.println("Rosbot Serial Monitor Test");
}

void loop() {
  Serial.print("Hello from Rosbot! millis=");
  Serial.println(millis());
  delay(1000);
}
```

컴파일 및 업로드:
```bash
arduino-cli compile --fqbn arduino:avr:uno SerialTest/
arduino-cli upload -p /dev/ttyUSB0 --fqbn arduino:avr:uno SerialTest/
```

시리얼 출력 확인 (Ctrl+C로 종료):
```bash
# 방법 1 — arduino-cli 내장 모니터
arduino-cli monitor -p /dev/ttyUSB0 --config baudrate=9600

# 방법 2 — cat으로 간단 확인
cat /dev/ttyUSB0
```

정상 출력 예시:
```
Rosbot Serial Monitor Test
Hello from Rosbot! millis=0
Hello from Rosbot! millis=1000
Hello from Rosbot! millis=2000
Hello from Rosbot! millis=3001
```

---

### 방법 B — Python 시리얼 통신

라즈베리파이에서 Rosbot과 UART로 데이터를 주고받을 때 사용.

```bash
pip3 install pyserial
```

```python
import serial
import time

ser = serial.Serial('/dev/ttyUSB0', 9600, timeout=1)
time.sleep(2)  # Arduino 리셋 대기

ser.write(b'Hello\n')
print(ser.readline())

ser.close()
```

---

### 방법 C — 라즈베리파이 GPIO 핀헤더 직결

보드의 **树莓派接口(라즈베리파이 접구)** 핀을 통해 UART 직결 가능.

```bash
# 시리얼 포트: /dev/ttyAMA0 또는 /dev/serial0
python3 -c "import serial; s=serial.Serial('/dev/serial0', 9600); print(s.read(10))"
```

---

## I2C 음성인식 센서 (DFRobot DF2301Q)

### 센서 사양

| 항목 | 내용 |
|------|------|
| 제품명 | DFRobot Gravity Offline Language Self Learning Voice Recognition Sensor |
| 통신 방식 | I2C / UART |
| I2C 주소 | 0x64 |
| 내장 명령어 | 고정 121개, 커스텀 17개 |
| 라이브러리 | DFRobot_DF2301Q v1.0.0 |

### 라이브러리 설치

```bash
arduino-cli lib install "DFRobot_DF2301Q"
```

### I2C 연결 확인

```bash
# I2C 장치 스캔 (0x64 표시되면 정상)
```

`I2CScan/I2CScan.ino`:
```cpp
#include <Wire.h>

void setup() {
  Wire.begin();
  Serial.begin(9600);
  Serial.println("I2C Scanner");

  for (byte addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    byte err = Wire.endTransmission();
    if (err == 0) {
      Serial.print("Found device at 0x");
      if (addr < 16) Serial.print("0");
      Serial.println(addr, HEX);
    }
  }
  Serial.println("Done.");
}

void loop() {}
```

정상 출력:
```
I2C Scanner
Found device at 0x64
Done.
```

### 음성인식 테스트 스케치

`VoiceTest/VoiceTest.ino`:
```cpp
#include "DFRobot_DF2301Q.h"

DFRobot_DF2301Q_I2C DF2301Q;

void setup() {
  Serial.begin(115200);

  while (!DF2301Q.begin()) {
    Serial.println("Device not found, check connection...");
    delay(3000);
  }
  Serial.println("DF2301Q connected!");

  DF2301Q.setVolume(5);       // 볼륨 1~7
  DF2301Q.setMuteMode(0);     // 0: 소리 켜기, 1: 음소거
  DF2301Q.setWakeTime(20);    // 웨이크업 유지 시간 (초)

  uint8_t wakeTime = DF2301Q.getWakeTime();
  Serial.print("WakeTime = ");
  Serial.println(wakeTime);

  DF2301Q.playByCMDID(1);     // 웨이크업 응답음 재생
}

void loop() {
  uint8_t CMDID = DF2301Q.getCMDID();
  if (CMDID != 0) {
    Serial.print("Command detected! CMDID = ");
    Serial.println(CMDID);
  }
  delay(500);
}
```

컴파일 및 업로드:
```bash
arduino-cli compile --fqbn arduino:avr:uno VoiceTest/
arduino-cli upload -p /dev/ttyUSB0 --fqbn arduino:avr:uno VoiceTest/
```

시리얼 모니터 (baud rate 115200):
```bash
stty -F /dev/ttyUSB0 115200 raw && cat /dev/ttyUSB0
```

정상 출력 예시:
```
DF2301Q connected!
WakeTime = 20
Playing wake-up response...
Command detected! CMDID = 93
```

### 주요 API

| 함수 | 설명 |
|------|------|
| `DF2301Q.begin()` | 센서 초기화 (I2C 0x64) |
| `DF2301Q.getCMDID()` | 인식된 명령어 ID 반환 (없으면 0) |
| `DF2301Q.playByCMDID(id)` | ID에 해당하는 응답 음성 재생 |
| `DF2301Q.setVolume(1~7)` | 볼륨 설정 |
| `DF2301Q.setMuteMode(0/1)` | 음소거 설정 |
| `DF2301Q.setWakeTime(초)` | 웨이크업 유지 시간 설정 |

---

## 서보 모터 테스트

### 사양 및 핀

| 항목 | 내용 |
|------|------|
| 채널 수 | 10채널 |
| 사용 가능 핀 | 4, 7, 8, 11, 12, 13 (3핀 헤더: Signal / VCC / GND) |
| 라이브러리 | Servo v1.3.0 |

라이브러리 설치:
```bash
arduino-cli lib install "Servo"
```

### 테스트 스케치

`ServoTest/ServoTest.ino`:
```cpp
#include <Servo.h>

Servo myServo;
const int SERVO_PIN = 4;

void setup() {
  Serial.begin(9600);
  myServo.attach(SERVO_PIN);
  Serial.println("Servo Test Start");
  Serial.println("Commands: 0~180 (angle), s (sweep)");
}

void loop() {
  if (Serial.available()) {
    String input = Serial.readStringUntil('\n');
    input.trim();

    if (input == "s") {
      Serial.println("Sweeping 0 -> 180 -> 0");
      for (int angle = 0; angle <= 180; angle += 5) {
        myServo.write(angle);
        delay(30);
      }
      for (int angle = 180; angle >= 0; angle -= 5) {
        myServo.write(angle);
        delay(30);
      }
      Serial.println("Sweep done");
    } else {
      int angle = input.toInt();
      if (angle >= 0 && angle <= 180) {
        myServo.write(angle);
        Serial.print("Moved to ");
        Serial.print(angle);
        Serial.println(" degrees");
      } else {
        Serial.println("Invalid: enter 0~180 or 's' for sweep");
      }
    }
  }
}
```

컴파일 및 업로드:
```bash
arduino-cli compile --fqbn arduino:avr:uno ServoTest/
arduino-cli upload -p /dev/ttyUSB0 --fqbn arduino:avr:uno ServoTest/
```

### Python으로 각도 제어

```python
import serial, time

ser = serial.Serial()
ser.port = '/dev/ttyUSB0'   # 포트는 ls /dev/ttyUSB* 로 확인
ser.baudrate = 9600
ser.timeout = 2
ser.dtr = False              # 포트 오픈 시 Arduino 리셋 방지
ser.open()

time.sleep(1)
ser.reset_input_buffer()

def move(angle, wait=1.2):
    ser.write(f"{angle}\n".encode())
    time.sleep(wait)
    resp = b""
    while ser.in_waiting:
        resp += ser.read(ser.in_waiting)
        time.sleep(0.05)
    print(f"[{angle}도] => {resp.decode(errors='ignore').strip()}")

move(0)
move(90)
move(180)
move(90)

ser.close()
```

### 테스트 결과

| 명령 | 결과 |
|------|------|
| 0도 | 성공 |
| 45도 | 성공 |
| 90도 | 성공 |
| 135도 | 성공 |
| 180도 | 성공 |
| Sweep (0↔180) | USB 전류 부족 시 리셋 발생 → 외부 전원(6~12V) 연결로 해결 |

> **주의:** Sweep처럼 서보가 연속으로 움직일 때 전류가 급증해 USB 전원만으로 CH340이 리셋될 수 있습니다. 보드의 외부 전원 단자(6~12V)에 어댑터를 연결하면 안정적으로 동작합니다.

---

## GitHub 푸시

### 최초 설정 (1회)

```bash
# git 저장소 초기화
git init
git config user.email "popkim71@gmail.com"
git config user.name "pi"

# PAT 저장 (이후 자동 인증)
git config --global credential.helper store
echo "https://popkim71:<PAT>@github.com" > ~/.git-credentials
chmod 600 ~/.git-credentials

# remote 추가
git remote add origin https://github.com/popkim71/servo-control-aduino.git
```

### 커밋 & 푸시

```bash
git add 파일명
git commit -m "커밋 메시지"
git push -u origin master
```

---

## 현재 환경 상태 (설정 완료 기준)

| 항목 | 상태 |
|------|------|
| OS | Raspberry Pi OS (Linux 6.12.75) |
| CH340 드라이버 | 커널 내장 (자동 로드) |
| 시리얼 포트 | `/dev/ttyUSB0` |
| dialout 권한 | 설정 완료 |
| arduino-cli | 설치 완료 (`~/bin/arduino-cli` v1.5.1) |
