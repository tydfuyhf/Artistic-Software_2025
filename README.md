# Smart Pet Feeder

ESP32 기반 자동 반려동물 급식기 프로젝트입니다.  
모바일 앱에서 급식 스케줄을 등록하면 ESP32가 MQTT로 명령을 수신하고, 정해진 시간에 모터를 제어해 사료를 급여한 뒤 남은 무게와 급식 완료 상태를 다시 앱으로 전송합니다.

## Demo

### 시연 영상

<video src="assets/ILLI_demo.mp4" controls width="720"></video>

GitHub에서 영상이 바로 재생되지 않는 경우 아래 링크로 확인할 수 있습니다.

[시연 영상 보기](assets/ILLI_demo.mp4)

### 프로젝트 이미지

![프로젝트 포스터](assets/ILLO_poster.jpg)

![대회 사진](assets/ILLO_대회.jpg)

![상장](assets/ILLO_상장.jpg)

## 담당 역할

이 저장소에서 제가 중점적으로 담당한 부분은 **ESP32와 앱 사이의 MQTT 통신 구조 설계 및 구현**입니다.

- ESP32 MQTT 클라이언트 초기화 및 HiveMQ Cloud 브로커 연결
- 앱에서 전송한 급식 스케줄 추가, 수정, 삭제 명령 수신
- JSON 기반 메시지 파싱 및 내부 스케줄 데이터 반영
- ESP32 `Preferences` 저장소를 이용한 스케줄 영속화
- 급식 완료 후 남은 무게와 실행 결과를 앱으로 publish
- MQTT 콜백과 실제 처리 로직을 분리해 메인 루프가 막히지 않도록 구성
- 연결이 끊겼을 때 일정 간격으로 재접속을 시도하는 로직 구현

## 주요 기능

- 앱에서 급식 시간과 급식량 설정
- ESP32가 MQTT 명령을 받아 스케줄 저장
- 저장된 스케줄에 따라 자동 급식 실행
- 로드셀을 이용한 사료 무게 측정
- RFID 인증 및 서보 제어
- 스텝 모터 기반 사료 배출
- 급식 완료 상태 MQTT 전송

## MQTT 통신 구조

MQTT 관련 코드는 `src/pet-feeder/MqttHandler.cpp`와 `src/pet-feeder/MqttHandler.h`에 분리되어 있습니다.

### 사용 토픽

| 방향 | 토픽 | 설명 |
| --- | --- | --- |
| App -> ESP32 | `feeder/ESP_FEEDER_01/command` | 앱에서 급식 스케줄 추가, 수정, 삭제 명령 전송 |
| ESP32 -> App | `feeder/ESP_FEEDER_01/response` | 스케줄 추가 후 ESP32에서 생성한 실제 ID 응답 |
| ESP32 -> App | `feeder/ESP_FEEDER_01/status` | 급식 완료 후 시간, 스케줄 ID, 남은 무게 전송 |

### 명령 메시지 예시

스케줄 추가:

```json
{
  "action": "set_schedule",
  "temp_id": "tmp-1",
  "time": "08:30",
  "amount": 50
}
```

스케줄 수정:

```json
{
  "action": "set_schedule",
  "id": 123456,
  "time": "19:00",
  "amount": 70
}
```

스케줄 삭제:

```json
{
  "action": "delete_schedule",
  "id": 123456
}
```

### 응답 메시지 예시

스케줄 추가 응답:

```json
{
  "action": "schedule_added",
  "temp_id": "tmp-1",
  "id": 123456,
  "time": "08:30",
  "amount": 50
}
```

급식 완료 상태:

```json
{
  "id": 123456,
  "time": "08:31",
  "weight": 42.5
}
```

## 코드 구조

```text
src/pet-feeder/
├── pet-feeder.ino       # 메인 실행 루프, Wi-Fi/NTP/MQTT/UnitTask 초기화
├── MqttHandler.cpp      # MQTT 연결, 수신 명령 처리, 상태 publish
├── MqttHandler.h
├── Unit_task.cpp        # 급식 스케줄 실행 및 장치 통합 제어
├── Feeder.cpp           # 사료 배출 모터 제어
├── WeightSensor.cpp     # 로드셀 무게 측정
├── Rfid.cpp             # RFID 인증
└── config.h             # Wi-Fi, MQTT, 핀 설정
```

테스트 및 개발 과정에서 사용한 개별 모듈 실험 코드는 `loadcell_*`, `RFID_ver_01`, `Speaker_ver_01`, `main_structure` 폴더에 포함되어 있습니다.

## 사용 기술

- ESP32
- Arduino IDE
- MQTT
- HiveMQ Cloud
- PubSubClient
- ArduinoJson
- Preferences
- HX711 Load Cell
- MFRC522 RFID
- ESP32Servo
- AccelStepper / TMCStepper

## 실행 방법

1. Arduino IDE에서 `src/pet-feeder/pet-feeder.ino`를 엽니다.
2. 필요한 라이브러리를 설치합니다.
   - PubSubClient
   - ArduinoJson
   - HX711
   - MFRC522
   - ESP32Servo
   - AccelStepper
   - TMCStepper
3. `src/pet-feeder/config.h`에서 Wi-Fi, MQTT 브로커, 토픽, 핀 설정을 환경에 맞게 수정합니다.
4. ESP32 보드를 선택한 뒤 업로드합니다.
5. 앱 또는 MQTT 클라이언트에서 command 토픽으로 JSON 명령을 publish해 동작을 확인합니다.

## 주의 사항

현재 `config.h`에는 Wi-Fi와 MQTT 접속 정보가 들어갈 수 있습니다.  
개인 공개 저장소에 올리기 전에는 실제 SSID, 비밀번호, MQTT 계정 정보를 제거하거나 예시 값으로 교체해야 합니다.

```cpp
namespace Config {
    namespace WIFI {
        static const char* SSID = "YOUR_WIFI_SSID";
        static const char* PASSWORD = "YOUR_WIFI_PASSWORD";
    }

    namespace MQTT {
        static const char* SERVER = "YOUR_MQTT_SERVER";
        static constexpr int PORT = 8883;
        static const char* USER = "YOUR_MQTT_USER";
        static const char* PASSWORD = "YOUR_MQTT_PASSWORD";
    }
}
```

## 회고

이 프로젝트를 통해 임베디드 장치와 앱이 직접 상태를 주고받는 IoT 통신 흐름을 구현해볼 수 있었습니다. 특히 MQTT 콜백에서 무거운 처리를 바로 수행하지 않고, 메시지를 저장한 뒤 메인 루프에서 처리하도록 분리하면서 ESP32 환경에서 안정적으로 통신을 유지하는 구조를 경험했습니다.
