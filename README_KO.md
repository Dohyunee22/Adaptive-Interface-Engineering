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

## 검증 결과

2026년 12월 7일 개발자가 실물 통합 시연을 진행하고 송신부와 수신부의 정상 작동을 확인했다. 기존 빌드 로그에는 양쪽 타깃의 컴파일 성공이 기록되어 있으며, BLE 호스트 시험은 9개 항목 모두 통과했다.

웹 시뮬레이션은 실물 장치와 별도로 동작한다. 이번 BLE 배포본의 능동 모터 출력은 비활성화되어 있다.

- [BLE 시험 결과](releases/2026-12-07-ble/DEMO_BLE_TEST_RESULTS.txt)
- [UI 시험 결과](releases/2026-12-07-ble/DEMO_UI_TEST_RESULTS.txt)
- [실물 검증 기록](releases/2026-12-07-ble/docs/release/2026-12-07/HARDWARE_VALIDATION.md)
- [변경 이력](releases/2026-12-07-ble/docs/release/2026-12-07/RELEASE_NOTES.md)
- [인수인계](releases/2026-12-07-ble/docs/release/2026-12-07/HANDOVER.md)
