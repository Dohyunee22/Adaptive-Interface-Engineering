# Accessible Dial

[English](README.md) | 한국어

<img src="docs/portfolio/media/white-studio-banner.svg" alt="Accessible Dial — White Studio" width="360" />

ESP32-S3 · ESP32 · C++ · WebAssembly · MQTT

[![SIL build](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/workflows/portfolio-web-regression.yml/badge.svg?branch=main)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/workflows/portfolio-web-regression.yml) [![Angle input tests](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/workflows/angle-input-porting.yml/badge.svg?branch=main)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/workflows/angle-input-porting.yml)

## 개요

2026년 임베디드 시스템 실험 프로젝트로 개발한 회전형 인터페이스이다. 하나의 다이얼로 메뉴 탐색, 설정값 변경 및 로컬 애플리케이션을 제어한다. 입력 처리와 출력 상태를 분리하며, 펌웨어의 C++ 모듈을 WebAssembly로 컴파일하여 물리 장치 연결 전 동일한 인터페이스 로직을 검증한다.

## 데모

<a href="https://accessible-dial-white.netlify.app/">
  <img src="docs/portfolio/media/sil-light-preview.png" alt="가상 다이얼, LCD 및 밝기 제어 화면" width="680" />
</a>

[웹 가상 실험실](https://accessible-dial-white.netlify.app/) · [SIL v1.1.0 릴리스](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/releases/tag/sil-v1.1.0) · [UI 디자인](docs/portfolio/DESIGN_GALLERY.md)

## 시스템 구성

```mermaid
flowchart LR
    I[회전 입력] --> A[입력 어댑터]
    A --> C[C++ 상태 머신]
    C --> L[LCD / 로컬 기능]
    C -->|MQTT 요청| R[Receiver]
    R -->|상태 응답| C
    C -. 공통 모듈 .-> W[WASM / SIL]
```

| 구성 | 역할 |
| --- | --- |
| ESP32-S3 Sender | 각도 입력 처리, 메뉴 상태 관리, LCD, 로컬 기능 |
| ESP32 Receiver | RGB PWM, LED Matrix, Buzzer, 출력 상태 보고 |
| MQTT | 제어 요청 및 상태 응답. 요청값과 확인값을 구분 |
| Node-RED | 읽기 전용 상태 모니터링 |
| C++ / WebAssembly | 공통 제어 모듈 및 가상 장치 모델 |

위 구성은 설계 및 소프트웨어 구현 범위이며, Sender와 Receiver의 실제 통신 통합은 별도 시험 대상이다.

## 구현

- **회전 입력:** 각도 차분, 방향 판별, 래핑 처리, 무효 샘플 및 입력 공백 처리. 현재 페이지와 모드에 따라 메뉴 탐색, 설정값 변경, 로컬 기능의 입력을 분리한다.
- **밝기 제어:** 0~100% 설정값을 8-bit PWM 값으로 변환한다. 일치하는 상태 응답을 수신한 경우에만 확인값을 갱신하며, 중복·지연 응답 및 연결 오류를 처리한다.
- **인터페이스:** White Edition, LCD 페이지 16개, 메뉴 라벨 89개, 9×8 LED Matrix 논리 패턴 15종, 타이머·스톱워치·Blocks. 실행 중인 로컬 기능은 회전 입력을 자체 처리한다.
- **음향:** 설정값 확인음, 방향·경계값 알림, 모스 부호, 음계 및 멜로디를 구현한다.
- **상황 인식:** 조도 구간별 선호도를 제한된 이동평균으로 갱신하고, 회전 입력에 따라 미세 조작 감도를 조정한다. 학습된 ML 모델은 사용하지 않는다. 조도 입력은 기본 비활성화 상태이며 SIL에서는 가상 센서값을 사용한다.
- **공통 소스:** 펌웨어 헤더 15개를 SIL 빌드에서 재사용한다. 오프라인 각도 재생 도구는 시간 정보가 포함된 CSV를 C++ UI 모델의 입력으로 사용한다.

[제어 로직](docs/portfolio/ENGINEERING_CASE_STUDY.md) · [하드웨어 및 상황 인식](docs/portfolio/HARDWARE_AND_ADAPTIVE_IOT.md) · [소스 관리](docs/portfolio/SOURCE_OWNERSHIP.md) · [각도 입력 재생](tools/angle-input-porting/README.md)

## 검증

### Software-in-the-Loop (SIL v1.1.0)

| 시험 | 범위 및 결과 |
| --- | --- |
| 코어 회귀 | 5개 시험 모음, 고정 시드 가상 이벤트 20,000개 통과 |
| 메뉴 탐색 | 조명 이외의 88개 경로(거부 동작 포함) 검증 |
| 상태 응답 경계 | 타이머·스톱워치·게임 종료 시퀀스 100개 검증 |
| Chromium | 데스크톱·모바일 입력, 로컬 기능 입력 제한, 가상 ACK 검증 |
| 빌드 및 배포 | WASM 빌드, 브라우저 시험, 릴리스 CI 통과 |

[릴리스 CI](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/runs/47157536520) · [상세 시험 기록](docs/portfolio/VERIFICATION.md)

### 타깃 빌드 및 Receiver 실물 시험 (2026-12-05)

PlatformIO 6.2.0 / Espressif32 6.9.0 / Arduino-ESP32 2.0.17. 실물 시험 보드는 Kepler-ESP-A(ESP32-D0WDQ6 rev. 1.0)이며 USB 단독 진단 환경에서 시험하였다.

| 시험 항목 | 결과 |
| --- | --- |
| ESP32-S3 Sender / ESP32 Receiver 컴파일 | 2/2 통과 |
| Receiver 펌웨어 업로드 | 성공, 기록된 Flash 쓰기 해시 일치 |
| PWM 설정값 전수 검사 | 101/101 |
| 반복 명령 | 50/50 |
| 상태 응답 및 Sequence | 158/158, Matrix 정상 상태 보고 |
| 입력 예외 처리 | 범위 초과, 비정상 프레임 및 상태 보존 시험 통과 |
| 음향 순차 실행 | 29종 × 3회, 87회 완료 로그 확인 |
| 실물 진단 도구 및 기록 | Python 도구 2종, 중간 PASS 기록 188건 보존 |

PWM과 Matrix 수치는 UART 보고값이며 광량·파형 계측 결과가 아니다. 음향은 임시 진단 펌웨어의 재생 완료 로그이다. 188건은 전체 실물 시험 완료 건수가 아닌 중간 기록이며, 위 항목과 중복된다.

[Receiver 실물 검증 기록](docs/portfolio/RECEIVER_HARDWARE_VALIDATION.md) · [진단 도구](tools/hardware-validation/README.md) · [검증 자료 반영 커밋](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/commit/07b6619edff17eb80e85e968e66c31c7c2f6100b)

## 빌드 및 실행

필요 환경: wasm32 지원 clang++, wasm-ld, Node.js 22, Python 3.

```bash
cd hardware-handover/web/white-studio-minimal
bash build.sh
bash test.sh
python3 -m http.server 8000 --bind 127.0.0.1 --directory site
```

브라우저에서 http://127.0.0.1:8000 접속. 생성된 HTML과 WASM은 Git 추적 대상에서 제외하며, 릴리스에는 시험을 거친 정적 파일과 SHA-256 체크섬을 포함한다.

[브라우저 시험 환경](hardware-handover/web/white-studio-minimal/README.md)

## 소스 구조

| 경로 | 내용 |
| --- | --- |
| [`hardware-handover/firmware/AccessibleDial/`](hardware-handover/firmware/AccessibleDial/) | 현재 Sender·Receiver 펌웨어 |
| [`hardware-handover/web/white-studio-minimal/`](hardware-handover/web/white-studio-minimal/) | 현재 SIL 시뮬레이터 |
| [`tools/angle-input-porting/`](tools/angle-input-porting/) | 각도 CSV 재생 및 어댑터 시험 |
| [`tools/hardware-validation/`](tools/hardware-validation/) | Receiver 진단 및 음향 시험 도구 |
| [`docs/portfolio/`](docs/portfolio/) | 설계, 개발 이력, 시험 기록 |
| `.github/workflows/` | 빌드, 회귀 시험, 릴리스 자동화 |

루트의 `firmware/`, `web/`는 이전 버전의 스냅샷이다. 현재 통합 기준 소스는 `hardware-handover/`이다.

## 검증 범위 및 남은 작업

- 실측 회전 데이터와 Sender 상태 머신 및 LCD 연동
- RGB 광량·PWM 파형, Matrix 실제 픽셀 출력, Buzzer 청음 및 음향 계측
- CdS 조도 센서, 터치 입력, MQTT 및 Node-RED 실물 연동
- 장시간 안정성 및 사용자 접근성 평가, 능동형 햅틱 별도 검증

REAL CUBE는 현재 범위에서 제외한다. 접근성은 설계 목표이며 인증 또는 사용자 평가를 완료했다는 의미는 아니다.

## 담당 업무

소프트웨어 및 인터페이스 통합: 요구사항 정의, 회전 인터페이스와 제어 로직 설계, 펌웨어·웹 통합, 시험 및 릴리스 관리, 하드웨어 연동 지원.

[담당 업무](CONTRIBUTIONS.md) · [개발 이력](docs/portfolio/DEVELOPMENT_MILESTONES.md) · [하드웨어 인수인계](hardware-handover/START_HERE_KR.md)

<!-- ACCESSIBLE_DIAL_INTEGRATION_HISTORY_START -->
## 개발 이력 및 기여 범위

본 프로젝트는 팀 프로젝트이며, 본 저장소는 작성자의 독립 개발 및 시스템 통합 성과를 중심으로 구성한다.

- 최초 UI 디자인, 시스템 아키텍처, C++ 상태 머신 및 검증 환경을 독립적으로 설계·구현하였다.
- 2026년 12월 5일 중간 점검 V2 전체를 단독으로 개발·검증·문서화하여 팀에 전달하였다.
- 조원은 해당 V2와 작성자의 기술 지원을 바탕으로 후속 개발을 진행하였다.
- 작성자는 이후 소프트웨어 병합, LCD 안정화, 통신 통합 및 디버깅을 수행하였다.
- 조원 고유 소스와 비공개 공동 통합 산출물은 공개 대상에서 제외한다. 기존 기여 및 제3자 라이선스는 존중한다.

독립 V2 검증: 원본 소스 19개 해시 일치, 양방향 입력 1,000회, 가상 이벤트 20,000건, UI 16페이지·89개 메뉴. 소프트웨어 시험과 실물 검증의 범위는 구분한다.
<!-- ACCESSIBLE_DIAL_INTEGRATION_HISTORY_END -->

[독립 개발 V2 소스 및 검증 기록](releases/independent-v2/README_KR.md)
