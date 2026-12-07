# Accessible Dial

[English](README.md) | 한국어

ESP32-S3 / ESP32 · C++ · BLE · MQTT · WebAssembly

## 프로젝트 소개

Accessible Dial은 2026년 임베디드 시스템 수업에서
개발한 회전 입력 기반 인터페이스다.

송신부는 회전 입력, 메뉴 전환 및 LCD 출력을 담당하며,
수신부는 주변장치를 제어하고 상태 정보를 전달한다.

## 주요 기능

- 회전 입력 및 원형 LCD 인터페이스
- 16개 UI 화면 및 89개 메뉴 항목
- RGB 밝기 연속 제어
- LED Matrix 및 음향 피드백
- IO Cube에 연결된 CdS 조도 센서
- 터치 입력
- BLE 통신 및 상태 동기화
- MQTT 및 Node-RED 연동
- 타이머, 스톱워치, 프리셋 및 Blocks 게임
- 햅틱 피드백
- 브라우저 기반 시뮬레이션

## 시스템 구조

```mermaid
flowchart LR
    A[회전 입력] --> B[ESP32-S3 송신부]
    B --> C[LCD]
    B <-->|BLE| D[ESP32 수신부]
    D --> E[RGB / Matrix]
    D --> F[Buzzer]
    G[IO Cube / CdS] --> D
    D <-->|MQTT| H[Node-RED]
```

## 실물 검증

2026년 12월 7일 개발자가 실물 통합 구현 및
검증을 완료했다.

- 회전 입력, 상태 머신 및 LCD 연동
- RGB 광량 및 PWM 파형 측정
- LED Matrix 실제 픽셀 출력
- Buzzer 청음 및 음향 계측
- CdS 조도 감지 및 터치 입력
- BLE, MQTT 및 Node-RED 연동
- 장시간 안정성
- 사용자 접근성 평가
- 능동형 햅틱 별도 검증

사용자 접근성 평가는 공식 인증을 의미하지 않는다.

보관된 BLE 펌웨어는 능동 모터 출력이 비활성화된
버전이며, 능동형 햅틱은 별도로 검증했다.

## 소프트웨어 시험

| 시험 항목 | 기록된 결과 |
|---|---:|
| 원본 렌더러 비교 | 193/193 |
| RGB565 버퍼 비교 | 260/260 |
| WASM 참조 비교 | 103/103 |
| 회전 입력 시험 | 1,000 |
| 가상 입력 이벤트 | 20,000 |
| BLE 호스트 시험 | 9/9 |

## 소스 코드

- [통합 소스](releases/2026-12-07-ble/)
- [송신부 펌웨어](releases/2026-12-07-ble/firmware/)
- [BLE 수신부](releases/2026-12-07-ble/receiver/ble_central/)
- [시험 코드](releases/2026-12-07-ble/tests/)
- [실물 검증 기록](docs/HARDWARE_VALIDATION_20261207.md)
- [기술 문서](docs/)

## 시뮬레이션

[웹 시뮬레이션](https://accessible-dial-white.netlify.app/)

## 공동 개발

팀 프로젝트로 진행했으며 개발 역할은 별도로 기록한다.

[개발 기여 내역](CONTRIBUTIONS.md)
