# Accessible Dial

[English](README.md)

Accessible Dial은 다이얼 회전 입력으로 조명, 음향 및 여러 장치 기능을 제어하는 임베디드 인터페이스다. ESP32-S3 송신부와 ESP32 수신부를 BLE로 연결한다. 송신부는 원형 LCD 인터페이스를 제공하고 수신부는 외부 주변장치를 제어한다.

## 주요 기능

- 다이얼 입력 및 원형 LCD 메뉴(16개 화면, 89개 메뉴 항목)
- BLE 통신, 상태 동기화 및 수신 응답 처리
- RGB 조명, LED 매트릭스, 조도 센서 및 음향 피드백
- 타이머, 스톱워치, 게임 및 프리셋
- 브라우저 기반 SIL 시뮬레이션

## 소스 구성

| 디렉터리 | 내용 |
| --- | --- |
| [`firmware/`](releases/2026-12-07-ble/firmware/) | ESP32-S3 송신부 |
| [`receiver/ble_central/`](releases/2026-12-07-ble/receiver/ble_central/) | ESP32 BLE 수신부 |
| [`original_web/`](releases/2026-12-07-ble/original_web/) | 브라우저 시뮬레이션 |
| [`host/`](releases/2026-12-07-ble/host/) | PC 연동 |
| [`tests/`](releases/2026-12-07-ble/tests/) | 소프트웨어 시험 |
| [`docs/release/2026-12-07/`](releases/2026-12-07-ble/docs/release/2026-12-07/) | 배포 및 검증 기록 |

## 실물 검증

2026년 12월 7일 개발자가 송신부와 수신부의
통합 구현 및 실물 검증을 완료했다.

- 회전 입력, 상태 머신 및 LCD 연동
- RGB 광량 및 PWM 파형 측정
- LED Matrix 픽셀 출력
- Buzzer 청음 및 음향 계측
- CdS 조도 센서 및 터치 입력
- BLE, MQTT 및 Node-RED 통신
- 장시간 안정성 및 사용자 접근성 평가
- 능동형 햅틱 별도 검증

환경 정보는 IO Cube에 연결된 CdS 조도 센서를
통해 수집한다.

등록된 BLE 배포본은 능동 모터 출력이 비활성화된
버전이며, 능동형 햅틱은 별도로 검증했다.

기존 BLE 호스트 시험은 9개 항목 모두 통과했다.

[실물 검증 기록](docs/HARDWARE_VALIDATION_20261207.md)

## 시뮬레이션

[웹 시뮬레이션](https://accessible-dial-white.netlify.app/)

## 공동 개발

팀 프로젝트로 진행했으며 개발 역할은
[CONTRIBUTIONS.md](CONTRIBUTIONS.md)에 기록한다.
