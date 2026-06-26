# smartfarm-arduino

Arduino(Uno/Nano)와 HC-06 블루투스 모듈을 이용한 스마트팜 센서/제어 펌웨어입니다.  
Pi5(`smartfarm-python`)의 명령을 수신하고 센서 데이터를 블루투스로 전송합니다.

---

## 하드웨어 구성

| 부품 | 역할 |
|------|------|
| Arduino Uno / Nano | 메인 MCU |
| HC-06 | 블루투스 시리얼 통신 (Pi5 ↔ Arduino) |
| DHT11 | 온도 / 습도 센서 |
| 조도센서 (CdS) | 아날로그 조도 읽기 |
| RGB LED | 상태 표시 |
| 릴레이 모듈 ×2 | 수도펌프 / 팬 ON·OFF |

---

## 핀 배치

```
DHT11 DATA  → D7
HC-06 TXD   → D8  (Arduino RX)
HC-06 RXD   → D9  (Arduino TX)
LED_R       → D2
LED_G       → D3
LED_B       → D4
PUMP 릴레이  → D5
FAN  릴레이  → D6
조도센서     → A1
```

> HC-06 VCC: 3.3V 또는 5V (모듈 스펙 확인), GND 공통

---

## 라이브러리

Arduino IDE → 라이브러리 관리자에서 설치:

- **DHT sensor library** (Adafruit)
- **SoftwareSerial** (기본 내장)

---

## 블루투스 명령 프로토콜

Pi5 → Arduino (명령, `\n` 종료):

| 명령 | 동작 |
|------|------|
| `READ_SENSOR` | DHT11 + 조도 읽기 후 응답 전송 |
| `LED_ON` | R·B LED ON |
| `LED_OFF` | R·B LED OFF |
| `PUMP_ON` | 펌프 릴레이 ON |
| `PUMP_OFF` | 펌프 릴레이 OFF |
| `FAN_ON` | 팬 릴레이 ON |
| `FAN_OFF` | 팬 릴레이 OFF |

Arduino → Pi5 (응답):

| 응답 | 의미 |
|------|------|
| `SENSOR:습도:온도:조도` | 센서 정상 읽기 결과 |
| `ERR:DHT_FAIL` | DHT 읽기 실패 |
| `ERR:SENSOR_COOLDOWN` | 2초 내 재요청 거부 |

예시 응답:
```
SENSOR:55.20:24.80:312
```

---

## 주요 변경 이력

| 항목 | 내용 |
|------|------|
| `cmdStr` 전역 → `cmd` 로컬 | 명령이 loop마다 반복 실행되던 버그 수정 |
| DHT 쿨다운 추가 | 2초 내 재요청 시 `ERR:SENSOR_COOLDOWN` 반환 |
| PUMP / FAN 핀 추가 | D5(펌프), D6(팬) 릴레이 제어 |
| 초기 핀 상태 LOW | 전원 인가 시 릴레이 오동작 방지 |
| `handleCommand()` 분리 | loop 가독성 개선 |

---

## HC-06 페어링 설정

```bash
# Pi5에서 블루투스 페어링 (최초 1회)
bluetoothctl
  scan on
  pair <HC-06 MAC>
  trust <HC-06 MAC>
  quit

# RFCOMM 바인딩
sudo rfcomm bind 0 <HC-06 MAC>
# → /dev/rfcomm0 생성됨

# 부팅 시 자동 바인딩: /etc/rc.local 에 위 명령 추가
```
