# Accessible Dial

[English](README.md) | 한국어

Accessible Dial은 임베디드 시스템 수업에서 개발한 회전 입력 기반 인터페이스다. ESP32-S3 송신부는 회전 입력, 애플리케이션 상태, LCD 출력을 담당한다. ESP32 수신부는 주변장치를 제어하고 BLE로 상태 정보를 전달한다.

## 주요 기능

- 회전·정지 기반 메뉴 조작 (16개 화면, 89개 메뉴 항목)
- RGB 밝기 연속 제어, LED Matrix, Buzzer
- IO Cube에 연결한 CdS 조도 센서
- 타이머, 스톱워치, 프리셋 및 Blocks 게임
- BLE 통신, 상태 보고 및 ACK 처리
- WebAssembly 기반 웹 시뮬레이션

개발자는 MQTT, Node-RED, 터치 입력 및 능동형 햅틱도 별도로 검증했다고 보고했다. 아래 BLE 소스는 능동 모터 제어 배포본과 구분한다.

## 소스 및 문서

- [12월 7일 실물 확인 기준 소스](releases/2026-12-07-hardware-verified/)
- [송신부 펌웨어](releases/2026-12-07-hardware-verified/firmware/)
- [BLE 수신부](releases/2026-12-07-hardware-verified/receiver/ble_central/)
- [웹 시뮬레이션 소스](releases/2026-12-07-hardware-verified/original_web/)
- [실물 검증](docs/HARDWARE_VALIDATION_20261207.md)
- [변경 이력](docs/RELEASE_NOTES_20261207.md)
- [BLE 시험 기록](releases/2026-12-07-hardware-verified/DEMO_BLE_TEST_RESULTS.txt)
- [개발 기여 내역](CONTRIBUTIONS.md)

기존 저장소 디렉터리와 배포본은 개발 이력으로 보존한다. 현재 BLE 통합 기준은 12월 7일 소스다.

## 검증

개발자는 2026년 12월 7일 실물 통합 및 정상 동작을 확인했다고 보고했다. 보관된 소스를 대상으로 호스트 회귀 시험도 재실행했다.

| 시험 | 결과 |
|---|---:|
| 원본 렌더러 비교 | 193/193 |
| RGB565 버퍼 비교 | 260/260 |
| 회전 입력 시험 | 1,000 |
| 가상 입력 이벤트 | 20,000 |
| BLE 호스트 시험 | 9/9 |
| WebAssembly 빌드 및 웹 회귀 시험 4개 | PASS |

보관된 BLE 소스는 모터 출력이 비활성화되어 있다(`driveOn=false`). 능동형 햅틱 검증 결과는 별도로 구분한다. 접근성 평가는 공식 인증을 의미하지 않는다.

## 시뮬레이션

[웹 시뮬레이션](https://accessible-dial-white.netlify.app/)

웹 시뮬레이션은 실물 장치와 독립적으로 실행된다. 소스 등록만으로 기존 웹사이트가 자동 갱신되는 것은 아니다.

## 개발

프로젝트 개발자가 위 소프트웨어 작성 및 통합을 수행했다. 기존 공동 개발 기여 내역과 제3자 라이선스는 유지한다.
