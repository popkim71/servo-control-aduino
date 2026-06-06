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
