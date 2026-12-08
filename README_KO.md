# Accessible Dial

[English](README.md) | 한국어

<img src="docs/portfolio/media/white-studio-banner.svg" alt="Accessible Dial — White Studio" width="360" />

ESP32-S3 · ESP32 · C++ · WebAssembly · MQTT

[![SIL build](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/workflows/portfolio-web-regression.yml/badge.svg?branch=main)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/workflows/portfolio-web-regression.yml) [![Angle input tests](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/workflows/angle-input-porting.yml/badge.svg?branch=main)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/workflows/angle-input-porting.yml)

<!-- ACCESSIBLE_DIAL_README_OVERVIEW_START -->
## 01. 프로젝트 개요

ESP32-S3와 ESP32를 사용한 회전형 임베디드 인터페이스이다. 다이얼 회전과 정지(dwell) 동작으로 메뉴 탐색, 조명 밝기 조절, 음향 및 사용자 서비스를 제어한다.

UI는 C++ 상태 머신으로 구성하고 Sender와 Receiver는 BLE로 연결한다. 같은 UI 로직을 WebAssembly로 컴파일하여 브라우저 시뮬레이션과 CSV 기반 오프라인 시험에 사용한다.

2026-12-07 최종 통합 과정에서 LCD 갱신, BLE 통신, RGB 출력, Matrix 위치 보정 및 음향 재생 관련 오류를 수정했다.

| 구현 상태 | UI | 가상 입력 시험 | BLE 통합 시험 |
| --- | --- | --- | --- |
| **Hardware Implementation: SUCCESS** | 16페이지 / 89메뉴 | 20,000 이벤트 PASS | 9/9 호스트 시험 PASS |

2026-12-07 팀 실물 연동 성공 보고 기준. 기능별 계측 및 능동 햅틱의 물리적 검증은 별도 범위이다.

![원본 White Edition UI 디자인](releases/independent-v2/docs/assets/original-ui-board.png)

## 02. 설계 목적

- 다이얼 회전 및 정지 입력으로 메뉴 탐색과 설정값 변경.
- 입력 처리, UI 상태, 렌더링, 통신 및 출력 모듈 분리.
- 밝기 요청값과 수신기 적용 보고값의 구분 및 연결 장애 대응.
- CSV Replay 및 오프라인 SIL로 UI 상태 전환과 오류 처리 시험.

## 03. 주요 기능 및 조작

| 기능 | 구현 내용 |
| --- | --- |
| Rotary UI | 회전으로 메뉴 탐색·설정 변경, 상태별 정지 기반 선택 및 확인 |
| Light | 0–100% 논리 밝기, 1/10/25% 조절 프로파일, 요청/적용 상태 표시 |
| LCD | White Edition 부팅 화면, 16페이지/89메뉴, 테마 및 상태 안내 |
| Context | CdS 조도 정보, 환경 추천, 선호도, 감도, 프리셋, Scene/Capsule |
| Services | Timer, Stopwatch, Focus, Blocks 및 화면 전환 후 서비스 상태 유지 |
| Feedback | RGB, Matrix 시각 표현, 음향, Quiet, Secret Melody, Sound Sculpture |
| Communication | BLE 기반 두 보드 연동, 유효 ACK, 세션 관리, USB 진단 |
| Virtual Lab | C++/WASM 기반 가상 UI, CSV Replay, 가상 ACK, 오류 재현 |
| Haptic semantics | 논리적 경계·선택·확인·장애 이벤트의 구분; 능동 모터 구동 검증과 별개 |

## 04. 시스템 아키텍처

```mermaid
flowchart LR
    A[Rotary input] --> B[Sender ESP32-S3]
    B --> C[C++ UI state machine]
    C --> D[LCD rendering]
    C <-->|BLE request / ACK| E[Receiver ESP32]
    E --> F[RGB / Matrix / Audio]
    G[CdS ambient input] --> E
    H[CSV Replay / WASM] --> I[Offline SIL]
    I -. Regression .-> C
```

최종 BLE 경로와 이전 MQTT/Node-RED 개발 경로는 별도로 관리하였다. 가상 실험실은 실제 장치와 독립적으로 동작하며 최신 BLE 펌웨어의 물리 출력을 직접 재현하지 않는다.

## 05. 기술 스택 및 환경

| 구분 | 기술 |
| --- | --- |
| Embedded | ESP32-S3 Sender, ESP32 Receiver, Arduino/C++, PlatformIO |
| UI | 원형 GC9A01A LCD, RGB565, 스냅샷 기반 렌더링, Bauhaus White Edition |
| Communication | BLE GATT, USB 시리얼; 이전 MQTT/Node-RED 경로 |
| Web / SIL | C++17, WebAssembly, HTML/CSS, JavaScript, Node.js, CSV |
| Validation | native C++ 회귀, Python unittest, 픽셀 비교, SHA-256 |

<!-- ACCESSIBLE_DIAL_CODE_REFERENCE_START -->
### V2 소프트웨어 모듈

| 함수 / 모듈 | 역할 |
| --- | --- |
| `AngleInput::update()` | 각도 입력 유효성 및 연속성 검사 |
| `AnglePort::Adapter::sample()` | 각도 기록을 논리 입력 이벤트로 변환 |
| `DialLogic` | 회전 증분 및 설정값 처리 |
| `CalmInput::Gate::filter()` | 메뉴 탐색 입력 제한 |
| `RotaryUI` | 메뉴 및 편집 상태 전환 |
| `white_ui_core.h` | White Edition UI 상태 관리 |
| `white_ui_view.h` | UI 화면 표현 |
| `replayInit()` | 오프라인 재생 초기화 |
| `replayAngle()` | 기록된 각도 입력 재생 |
| `replayStatus()` / `replayMoved()` | 입력 추적 상태 및 움직임 판정 반환 |
| `replay.cjs` | CSV 입력 및 WASM 재생 |

### 최종 통합본 라이브러리 버전

12월 7일 통합본의 `platformio.ini` 설정 기준이다. 공개 SIL의 설치 의존성과는 별개이다.

| Platform / Library | Version |
| --- | --- |
| Espressif32 | 6.9.0 |
| Adafruit GFX | 1.11.11 |
| Adafruit GC9A01A | 1.1.1 |
| Adafruit BusIO | 1.16.2 |
| NimBLE-Arduino | 1.4.3 |
| Adafruit IS31FL3731 | 2.0.2 |

<!-- ACCESSIBLE_DIAL_CODE_REFERENCE_END -->

## 06. 통합 및 디버깅 (2026-12-07)

12월 5일 단독 개발한 V2를 팀에 전달했다. 12월 7일 공유 소프트웨어를 기존 UI 및 Receiver 코드와 통합하고 다음 항목을 수정했다.

| 문제 | 수정 내용 | 시험 결과 |
| --- | --- | --- |
| LCD 깜빡임·불필요한 갱신 | 이전/현재 RGB565 스트립 비교, 변경 타일 묶음 전송, 동일 프레임 전송 생략 | 260 프레임 픽셀 일치; 동일 프레임 0 타일 전송 |
| 부팅·화면 복귀 | 최신 스냅샷 보존, 지연 갱신 요청 유지, 오류 복구 및 게임 진입/이탈 처리 | LCD worker 호스트 회귀 PASS |
| 원본 UI 호환성 | 회전·정지 UX, 원본 메뉴 순서·테마·게임·안내 유지 | 16페이지/89메뉴, 193 렌더러 비교 PASS |
| 회전 입력 경계 | 각도 래핑, 역방향, 유효하지 않은 입력, 샘플 간격 및 프로파일 변경 처리 | 1,000 양방향 입력 시험 PASS |
| BLE 연결 및 상태 불일치 | 세션 소유권, 적용 응답 검증, 읽기값 불일치 시 ACK 거부, 연결 손실 처리 | BLE 호스트 통합 시험 9/9 PASS |
| NOT_READY 및 상태 복구 | 논리 입력 준비 상태, 연결 손실·재동기화, 예외 이벤트 분류 | 가상 상태 및 오류 회귀 PASS; 실물 발생률 미계측 |
| RGB 출력 차이 | 논리 밝기와 출력 극성 분리, PWM 읽기값과 ACK 일치 검사 | 극성 및 불일치 처리 호스트 시험 PASS |
| Matrix 열 밀림 | 72픽셀을 보존하는 9열 순환 위치 보정, 출력 진단 | 보정 호스트 시험 PASS; 기판 원인 미확정 |
| CdS 상태 확인 | 조도 입력 지원, 센서 미연결 대체 환경, 상태 및 ADC 진단 | 선택 ADC·누락 Matrix 시험 PASS |
| 음향 서비스 충돌 | MUSIC1 복원, Quiet·연결·센서·서비스 상태에 따른 시작/중단, 세션 만료 처리 | 이벤트 순서·시작 조건·만료 시험 PASS |
| Arduino 컴파일 충돌 | 프로토콜 파서 명명 충돌 13곳 수정 | 사용자 Mac 기록상 양쪽 타깃 빌드 성공 |

**LCD 전송 효율:** 호스트 시험에서 전체 부팅 프레임의 전송 호출을 225회에서 15회로 줄였다(93.3% 감소). 실제 화면 FPS나 전송 지연, 광학적 품질을 측정한 결과는 아니다.

## 07. 검증 결과

| 시험 구분 | 결과 | 검증 범위 |
| --- | --- | --- |
| 원본 헤더 보존 | 19/19 일치 | 독립 V2 소스 비교 |
| 회전 입력 | 1,000회 PASS | 양방향 오프라인 시험 |
| 가상 회귀 | 20,000건 PASS | 결정적 합성 이벤트 |
| 메뉴·서비스 | 16페이지/89메뉴; 비-Light 경로 88개 도달 | 상태 머신, 가드·거부 포함 |
| 렌더링 | 193프레임 PASS | 원본 렌더러 비교 |
| LCD 버퍼 | 260프레임 PASS | RGB565 픽셀 비교 |
| WASM 참조 | 103행 일치 (97+6) | 원본 CSV 비교 |
| BLE | 9/9 PASS | 호스트 Sender/Receiver 소프트웨어 |
| 타깃 컴파일 | 2/2 성공 | 최종 사용자 Mac 기록 |
| PWM 보고값 | 101/101 | 12월 5일 Receiver UART 진단 |
| 반복 명령 | 50/50 | 동일 진단 표본 |
| 적용 응답 | 158/158 | 동일 진단 시퀀스·Matrix 상태 보고 |
| 실물 통합 | **성공** | 12월 7일 팀 동작 확인 보고 |

별도 진단 펌웨어와 최종 통합판의 시험 집단은 구분한다. UART 보고값은 실제 광량·전기 파형·음압이 아니며 서로 겹치는 시험 건수를 합산하여 신뢰도 지표로 사용하지 않는다. 실제 RGB·CdS·Matrix·음향의 기능별 계측과 능동 햅틱 시험은 별도 확인이 필요하다.

## 08. 설치 및 실행 — 공개 독립 SIL

macOS/Linux 기준 Git, Bash, Node.js가 필요하다. native 입력 시험에는 C++ 컴파일러가 필요하며 제공된 WASM은 별도 빌드 없이 재생할 수 있다.

```bash
git clone https://github.com/Dohyunee22/Adaptive-Interface-Engineering.git
cd Adaptive-Interface-Engineering/releases/independent-v2/sil
bash test.sh
node replay.cjs samples/synthetic_wrap_degrees.csv degrees normal
```

CSV 입력 형식: `ms,angle,valid`. 출력은 논리 증분, UI 페이지, 요청/가상 적용 상태 및 서비스 상태를 나타낸다. 위 명령은 실제 장치 없이 실행하는 소프트웨어 검증이다. [온라인 Virtual Lab](https://accessible-dial-white.netlify.app/)은 기존 배포 주소이며 최신 배포 상태는 별도 확인 대상이다.

## 09. 개발 이력 및 개인 기여

| 단계 | 기여 및 산출물 |
| --- | --- |
| 초기 설계 | 프로젝트 구조, 회전 UI/UX, C++ 상태 머신, 원형 화면 디자인, 웹 SIL 설계 및 구현 |
| 2026-12-05 중간 점검 | Angle Input Porting Kit V2 단독 설계·구현·시험·문서화 및 팀 전달 |
| 팀 후속 개발 | V2 기반 인터페이스 연동 지원 및 기술 협의 |
| 2026-12-07 통합 | 기존 UI 복원·유지, 공유 소프트웨어 병합, LCD 안정화, BLE 및 출력 경로 수정, 컴파일 오류 해결 |
| 최종 검증 | 오프라인 회귀와 로그 정리, 팀 실물 통합 확인 및 시연 |

공개 SIL에는 개인 개발 코드와 검증 자료를 수록한다. 최종 팀 통합본은 별도 보관한다.

## 10. 구현 상태

12월 7일 실물 연동 성공을 팀에서 확인했다. 광량, 전기 파형, 음압 등의 계측과 능동 햅틱 시험은 별도 검증 항목이다.

## 11. 시험 기록 및 라이선스

독립 V2 검증 기록은 [V2 문서](releases/independent-v2/docs/VALIDATION.md)를 참고한다. 통합 결과의 근거는 2026-12-07 보관본의 `DEMO_KR.md`, `DEMO_UI_TEST_RESULTS.txt`, `DEMO_BLE_TEST_RESULTS.txt` 및 사용자 빌드 기록이다. 기존 라이선스와 제3자 고지는 그대로 유지한다.

## 12. 저장소 구조 및 상세 문서

```text
firmware/                    # 임베디드 소스
hardware-handover/           # 기존 인수인계 자료
web/                         # 웹 UI 및 시뮬레이션
docs/                        # 설계·아키텍처·검증 기록
tools/                       # 개발 및 시험 도구
validation/                  # 시험 결과
releases/independent-v2/     # 독립 V2
```

[아키텍처](docs/ARCHITECTURE.md) · [알고리즘](docs/ALGORITHMS.md) · [디자인 갤러리](docs/portfolio/DESIGN_GALLERY.md) · [웹 엔지니어링](docs/portfolio/WEB_ENGINEERING.md) · [실물 진단](docs/portfolio/RECEIVER_HARDWARE_VALIDATION.md) · [V2 실행 안내](releases/independent-v2/README_KR.md) · [개발 기여](CONTRIBUTIONS.md) · [변경 이력](CHANGELOG.md)
<!-- ACCESSIBLE_DIAL_README_OVERVIEW_END -->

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


[독립 개발 V2 소스 및 검증 기록](releases/independent-v2/README_KR.md)
