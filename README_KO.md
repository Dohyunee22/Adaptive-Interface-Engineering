# Accessible Dial

[English](README.md) | 한국어

<img src="docs/portfolio/media/white-studio-banner.svg" alt="Accessible Dial — White Studio" width="360" />

ESP32-S3 · ESP32 · C++ · WebAssembly · MQTT

[![SIL build](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/workflows/portfolio-web-regression.yml/badge.svg?branch=portfolio-clean-20261207-220617)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/workflows/portfolio-web-regression.yml) [![Angle input tests](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/workflows/angle-input-porting.yml/badge.svg?branch=portfolio-clean-20261207-220617)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/workflows/angle-input-porting.yml)

<!-- ACCESSIBLE_DIAL_README_OVERVIEW_START -->
## 프로젝트 개요

Accessible Dial은 조명, 음향 및 사용자 서비스를 제어하는 회전형 임베디드 인터페이스이다. 다이얼을 돌려 메뉴와 설정값을 변경하고, 정지(dwell) 동작으로 선택하거나 확인한다. ESP32-S3 Sender, ESP32 Receiver, 원형 LCD를 사용했다. C++ UI는 WebAssembly로 컴파일하여 브라우저에서도 실행한다.

| 개발 기간 | 담당 작업 | 구현 상태 |
| --- | --- | --- |
| 2026년 11월~12월 7일 | UI, 입력 처리, 펌웨어, SIL, 통합 및 디버깅 | Hardware Implementation: SUCCESS (12월 7일 개발자 확인) |

원본 UI와 C++ 상태 머신, Angle Input Porting Kit V2, 웹 SIL을 개발했다. 이후 Sender/Receiver 연동과 오류 수정을 수행했다. 공개 V2 코드와 최종 통합 시험 기록의 배포 범위는 구분한다.

[Virtual Lab](https://accessible-dial-white.netlify.app/) · [V2 사용 안내](releases/independent-v2/README_KR.md)

![White Edition UI 디자인](releases/independent-v2/docs/assets/original-ui-board.png)

<!-- AD-INDIVIDUAL-CONTRIBUTIONS-START -->
## 프로젝트 기여자

**아주대학교 전자공학과**

### 김도현

Design & System Engineering

- 제품 콘셉트 구체화 및 기능 기획
- 시스템 아키텍처 구상 및 소프트웨어 모듈 설계
- 바우하우스 White Edition UI/UX 및 인터랙션 디자인
- 응용 계층 C++ 펌웨어 및 UI 상태 머신 개발
- 수신된 각도 데이터의 UI 이벤트 매핑 및 소프트웨어 연동
- BLE, MQTT 및 Node-RED 연동
- 웹 인터페이스, WebAssembly 및 SIL 개발
- Sender/Receiver 소프트웨어 통합
- LCD 렌더링 최적화
- 회귀 시험 및 검증
- GitHub, CI, 웹 배포 및 기술 문서화

### 윤태건

Original Concept & Haptic Hardware

- 초기 아이디어 제안
- 모터 기반 햅틱 진동 구현
- 회전 각도 감지(Angle Sensing) 및 각도 제어(Angle Control) 구현

### 공통 기여

- 디버깅 및 오류 해결

### 기여 범위 구분

물리적 각도 감지 및 모터 기반 햅틱 구현과
소프트웨어 입력 처리, 인터페이스 설계,
상태 관리 및 시스템 통합을 구분한다.

상기 내용은 보고된 개인별 수행 범위를 명시한 것이며,
기존 소스의 저작권 표기, 라이선스 및 제3자 고지는 유지한다.
<!-- AD-INDIVIDUAL-CONTRIBUTIONS-END -->

## 디버깅 및 설계 판단

### 1. LCD 갱신

기존 부팅 프레임은 225회의 전송 호출이 필요했다. 화면 갱신 시 불필요한 전송도 발생했다. 원본 렌더러는 유지하고 이전·현재 RGB565 스트립을 16×16 타일 단위로 비교했다. 인접한 변경 타일은 묶어서 전송하고, 동일 프레임은 전송하지 않는다. 지연 갱신 이후 화면을 복구할 때는 최신 스냅샷을 사용한다. 기존 렌더러를 유지한 이유는 UI를 바꾸지 않고 전송 호출을 줄이기 위해서다.

| 호스트 시험 | 결과 |
| --- | --- |
| 부팅 프레임 전송 호출 | 225회 → 15회 (93.3% 감소) |
| 동일 프레임 | 전송 타일 0개 |
| 버퍼와 참조 프레임 비교 | 260/260 일치 |
| 원본 렌더러 비교 | 193/193 PASS |

전송 호출 수는 호스트 시험 결과이며 실측 FPS나 지연 시간은 아니다. 최적화 전후 화면이 같은지 픽셀 비교로 확인했다.

### 2. BLE 상태 동기화

밝기 변경 요청과 실제 적용 보고는 다른 상태이다. 요청값과 Receiver 보고값을 분리하고 세션 검사를 유지했다. PWM 읽기값이 일치하지 않으면 성공 ACK를 반환하지 않도록 했다. 요청만 전송된 상태를 UI에서 적용 완료로 표시하지 않기 위해서다. 연결 손실과 세션 만료는 정상 응답과 구분하여 처리한다.

| 시험 | 결과 |
| --- | --- |
| Sender/Receiver 호스트 통합 | 9/9 PASS |
| PWM 보고값 (12월 5일 진단) | 101/101 |
| 반복 명령 (동일 진단 표본) | 50/50 |
| 적용 상태 응답 (동일 진단 시퀀스) | 158/158 |

호스트 시험은 GATT 및 하드웨어 모의 객체를 사용한다. UART 보고값은 광량이나 전기 파형의 계측값이 아니다.

### 3. 회전 입력 및 메뉴 전환

각도 래핑, 역방향 회전, 샘플 누락으로 의도하지 않은 메뉴 전환이 발생할 수 있다. V2에서는 입력 유효성 검사와 UI 상태 처리를 분리했다. 관련 모드 변경 시 입력 추적 상태를 초기화하고, 기록된 각도 데이터를 기존 C++ 로직으로 재생한다.

| 시험 | 결과 |
| --- | --- |
| 양방향 입력 | 1,000회 PASS |
| 결정적 가상 이벤트 | 20,000건 PASS |
| 서비스 / ACK 경계 시퀀스 | 100건 PASS |
| 원본 UI | 16페이지, 89개 메뉴 |
| WASM 참조 CSV | 103행 일치 (97+6) |

별도의 웹 상태 머신을 작성하지 않고 C++ 상태 처리 로직을 WASM에서 재사용했다. CSV Replay로 오류가 발생한 입력 순서를 실물 장치 없이 반복 확인할 수 있다.

### 기타 통합 수정 (2026-12-07)

| 대상 | 수정 및 시험 내용 |
| --- | --- |
| LCD worker | 부팅 오류 복귀, 지연 갱신, 최신 프레임 복원 |
| Matrix | 72픽셀을 보존하는 9열 순환 보정. 기판의 밀림 원인은 미확정 |
| RGB / CdS | 논리 밝기와 PWM 보고값 분리. 극성 및 센서 유무에 따른 분기 시험 |
| Audio | MUSIC1 복원, 재생 조건 및 연결 손실·세션 만료 처리 |
| 빌드 | 파서 식별자 충돌 수정. 제공된 ESP32-S3 빌드 기록상 성공 |

## 주요 기능 및 시스템 구조

| 기능 | 구현 내용 |
| --- | --- |
| Rotary UI | 회전·정지 입력, 메뉴 탐색 및 편집 상태 |
| Light | 0–100% 논리 밝기, 1/10/25% 조절 프로파일 |
| Context | CdS 입력, 선호도, 프리셋, Scene/Capsule |
| Services | Timer, Stopwatch, Focus, Blocks |
| Feedback | LCD, RGB, Matrix, Quiet, Secret Melody, Sound Sculpture |
| Communication | BLE GATT, ACK, USB 진단 |
| Simulation | C++/WASM UI, CSV Replay, 가상 ACK |
| Haptic semantics | 논리 경계·선택·확인·장애 이벤트. 능동 모터 검증과 별개 |

```mermaid
flowchart LR
    A[Rotary input] --> B[Sender ESP32-S3]
    B --> C[C++ UI state machine]
    C --> D[LCD renderer]
    C <-->|BLE request / ACK| E[Receiver ESP32]
    E --> F[RGB / Matrix / Audio]
    G[CdS input] --> E
    H[CSV / WASM] --> I[Offline SIL]
    I -. Regression .-> C
```

이전 MQTT/Node-RED 경로와 최종 BLE 경로는 별도이다. 가상 실험실은 논리 상태를 시험하며 최종판의 물리 출력을 재현하지 않는다.

## 소프트웨어 및 개발 환경

| 함수 / 모듈 | 역할 |
| --- | --- |
| `AngleInput::update()` | 입력 유효성 및 각도 연속성 검사 |
| `AnglePort::Adapter::sample()` | 각도 입력을 논리 이벤트로 변환 |
| `DialLogic` | 회전 증분과 설정값 처리 |
| `CalmInput::Gate::filter()` | 메뉴 탐색 입력 필터링 |
| `RotaryUI` | 메뉴 및 편집 상태 처리 |
| `white_ui_core.h` / `white_ui_view.h` | UI 상태 및 화면 표현 |
| `replayInit()` / `replayAngle()` | 입력 재생 초기화 및 실행 |
| `replayStatus()` / `replayMoved()` | 입력 추적 및 움직임 상태 반환 |
| `replay.cjs` | CSV 읽기 및 WASM 실행 |

시뮬레이션과 시험에는 C++17, WebAssembly, HTML/CSS, JavaScript, Node.js, Python unittest를 사용한다. 최종 통합판은 Arduino/C++ 및 PlatformIO 환경이다. 아래 버전은 12월 7일 통합판 설정 기준이며 공개 SIL 설치 의존성과는 별개이다.

| Platform / Library | Version |
| --- | --- |
| Espressif32 | 6.9.0 |
| Adafruit GFX | 1.11.11 |
| Adafruit GC9A01A | 1.1.1 |
| Adafruit BusIO | 1.16.2 |
| NimBLE-Arduino | 1.4.3 |
| Adafruit IS31FL3731 | 2.0.2 |

## 공개 SIL 실행 방법

필요 환경: Git, Bash, Node.js, C++ 컴파일러(macOS/Linux).

WASM 빌드에는 WebAssembly 대상 Clang/LLD가 필요하다. 시험 전에 `bash build.sh`로 WASM 파일을 생성한다.

```bash
git clone https://github.com/Dohyunee22/Adaptive-Interface-Engineering.git
cd Adaptive-Interface-Engineering/releases/independent-v2/sil
bash build.sh
bash test.sh
node replay.cjs samples/synthetic_wrap_degrees.csv degrees normal
```

CSV 입력 열은 `ms,angle,valid`이다. 출력에는 입력 증분, UI 페이지, 요청값과 가상 적용값, 서비스 상태가 기록된다. 위 명령은 소프트웨어 시험만 수행한다.

## 개발 및 검증 기록

| 시기 | 작업 |
| --- | --- |
| 초기 개발 | 회전 UI, C++ 상태 머신, White Edition 디자인, 웹 SIL |
| 2026-12-05 | V2 입력 포팅 키트 단독 개발, 시험 및 문서화 |
| 2026-12-07 | 원본 UI 복원, Sender/Receiver 통합, LCD·BLE 디버깅 및 출력 오류 수정 |

제공된 ESP32-S3 빌드 로그에는 RAM 80,340/327,680 B(24.5%), Flash 1,059,569/1,966,080 B(53.9%)가 기록되어 있다. 12월 7일 실물 연동 성공은 개발자 확인 기준이다. 호스트/SIL 시험과 UART 진단, 실물 동작 보고를 구분한다. 최종 시연 패키지에 능동 모터/FOC 시험은 포함되지 않으며, 광량·전기 파형·음압 계측도 별도 검증 항목이다.

제공된 12월 7일 통합 패키지에 `DEMO_KR.md`, `DEMO_UI_TEST_RESULTS.txt`, `DEMO_BLE_TEST_RESULTS.txt`, `MAC_UI_BUILD_EVIDENCE.txt`가 포함되어 있다. 이전 통합 ZIP은 비공개 Archive에 보관했다. 공개 V2 소스 및 시험 자료는 별도로 제공한다. 중복되는 시험 건수는 합산하지 않는다. Matrix 열 밀림의 물리적 원인과 장치의 계측 성능은 추가 검증 항목이다.

## 저장소 구조 및 상세 문서

```text
firmware/                 임베디드 소스
hardware-handover/        기존 인수인계 기록
web/                      웹 UI 및 시뮬레이션
docs/                     설계 및 시험 문서
tools/                    개발 및 시험 도구
validation/               검증 기록
releases/independent-v2/  독립 V2
```

[아키텍처](docs/ARCHITECTURE.md) · [알고리즘](docs/ALGORITHMS.md) · [디자인 갤러리](docs/portfolio/DESIGN_GALLERY.md) · [웹 개발](docs/portfolio/WEB_ENGINEERING.md) · [실물 진단](docs/portfolio/RECEIVER_HARDWARE_VALIDATION.md) · [V2 검증](releases/independent-v2/docs/VALIDATION.md) · [기여 기록](CONTRIBUTIONS.md) · [변경 이력](CHANGELOG.md)

기존 라이선스, 소스 출처 및 제3자 고지를 유지한다.
<!-- INDUSTRIAL_APPLICATIONS_START -->

## 공학적 역량 및 산업 분야 적용

본 프로젝트는 회전형 임베디드 HMI 프로토타입이다. 산업 현장의 직무 요구 역량을 실제 구현 코드 및 검증 방법과 비교하며, 양산 장비나 차량 개발 경험과 구분한다.

### 반도체 IT — 장비 제어 SW 및 검증

삼성전자 DS부문의 TSP총괄 S/W 개발 및 Foundry 설비기술 직무는 설비 동작 시퀀스, 임베디드 제어, 진단 소프트웨어 및 자동화를 다룬다. ASML의 장비 소프트웨어 직무는 장비 제어, 센서 관련 소프트웨어, 시스템 통합, 단위 시험 및 타깃 시험을 다룬다. 본 프로젝트에서는 센서 입력이나 장치 통신이 불안정할 때 제어 상태의 일관성을 유지하는 문제를 해결했다.

- **구현:** [`AngleInput::update()`](releases/independent-v2/sil/include/angle_input.h)와 [`AnglePort::Adapter::sample()`](releases/independent-v2/sil/include/angle_port.h)는 12비트 입력 범위(0–4095), 유효 여부를 검사하고 100ms 초과 공백 또는 모드·프로파일·방향 변경 시 추적 기준을 재설정한다. [`DialLogic`](releases/independent-v2/sil/include/dial_logic.h)은 각도 랩어라운드, 180° 방향 모호성 거부, 잔여 각도 누적을 처리한다.
- **검증:** [`test_adapter.cpp`](releases/independent-v2/sil/tests/test_adapter.cpp)는 양방향 랩어라운드, 잘못된 샘플, 101ms 공백, 반회전 모호성, 프로파일 변경 및 정수형 시간 카운터 롤오버를 시험한다. 양방향 입력 1,000회가 통과했다.
- **활용 — 삼성전자 DS·ASML:** 삼성전자 TSP S/W 개발에는 입력과 상태 전이의 분리, 요청값·적용 보고값 검증을 설비 조작 패널, 명령 시퀀싱 및 자동 회귀 시험에 응용할 수 있다. Foundry 설비기술에는 샘플 공백 복구와 진단 로그를 활용한 제어·통신 장애 분리 방법이 연계된다. ASML 장비 SW에는 모듈형 C++ 어댑터와 네이티브 시험을 센서 인터페이스 개발 및 소프트웨어 검증에 응용할 수 있다. 반도체 공정 설계, 수율 개선, 정밀 스테이지 제어 또는 양산 장비 검증 실적은 아니다.

### 모바일 IT — 임베디드 펌웨어 및 연결 장치 검증

Apple의 Firmware Validation 및 Bluetooth Firmware 직무는 저수준 하드웨어 인터페이스, 무선 연결 및 통합 오류 분석을 다룬다. 삼성전자 DX부문의 시스템·미들웨어 SW 직무는 펌웨어, 그래픽스, UI 및 네트워크를 다룬다. 본 프로젝트에서는 두 MCU를 기반으로 주변장치 통합, 화면 갱신 및 통신 상태 검증 문제를 다뤘다.

- **통신 구현:** 12월 7일 통합본은 밝기 요청값과 Receiver 적용 보고값을 구분한다. 보관된 BLE 호스트 시험 9건은 PWM 극성 및 읽기값 불일치, 선택적 센서·Matrix 경로, 세션 만료, 음향 재생 조건을 검사한다. PWM 읽기값이 불일치하면 성공 ACK를 반환하지 않는다.
- **렌더링 구현:** RGB565의 16×16 변경 타일을 묶어 전송해 전체 부팅 프레임의 호스트 전송 호출을 225회에서 15회로 줄였다(93.3% 감소). 버퍼 프레임 260/260이 참조 화면과 일치했고, 동일 화면은 0개 타일을 전송했다. 별도 원본 렌더러 비교 193회도 통과했다.
- **활용 — Apple·삼성전자 DX:** Apple 펌웨어 검증에는 BLE 호스트 시험 9건과 읽기값 불일치 시 성공 ACK 차단을 주변장치 연동 및 무선 통신 장애 재현 방법으로 응용할 수 있다. 삼성전자 DX 시스템·미들웨어 SW에는 변경 타일 기반 갱신과 참조 화면 비교를 자원 제약 환경의 디스플레이 최적화 및 정확성 검증에 응용할 수 있다. 두 개발 방식은 IoT 기기와 웨어러블 인터페이스에도 연계된다. Bluetooth 스택 자체 개발, RF 특성 측정, 물리 화면 지연 시간 측정, 모바일 OS 앱 개발 실적은 아니다.

### 자동차 IT — HMI 및 SIL 검증

현대자동차의 직무 소개는 인포테인먼트 및 차량 임베디드 SW를, 기아의 과거 차량 네트워크 품질 검증 공고는 제어기·네트워크 평가와 테스트 케이스 개발을 다룬다. 현대모비스의 IVI MCU SW 개발·검증 직무는 임베디드 제어기 개발과 사양 기반 기능 평가를 다룬다. 현대위아의 2026년 5월 채용 보도자료는 모빌리티 부품 제어, 시스템 개발 및 시험 분야를 제시한다. Bosch의 SiL/HiL 직무는 C++ 기반 임베디드 통합과 시뮬레이션 도구 개발을 다룬다. 본 프로젝트는 이와 연계되는 HMI 상태 전이 및 인터페이스 오류를 소프트웨어 환경에서 반복 검증한다.

- **구현:** [`white_ui_core.h`](releases/independent-v2/sil/simulation/include/white_ui_core.h)는 UI 상태를 각도 입력 처리와 분리하고, [`white_ui_view.h`](releases/independent-v2/sil/simulation/include/white_ui_view.h)는 화면 표현을 구성한다. [`replay_bridge.cpp`](releases/independent-v2/sil/simulation/replay_bridge.cpp)와 [`replay.cjs`](releases/independent-v2/sil/replay.cjs)는 WASM 및 CSV Replay를 통해 입력과 UI 상태를 검증한다.
- **검증:** [`test_replay.cjs`](releases/independent-v2/sil/tests/test_replay.cjs)는 CSV 유효성, 메뉴 전이, dwell, 샘플 유실 후 복구, 가상 ACK를 검사한다. V2 시험은 서비스 경계 시퀀스 100건, 결정론적 가상 이벤트 20,000건, 16페이지/89개 메뉴 라벨, 조건에 따라 거부되는 동작을 포함한 비조명 메뉴 경로 88개를 기록했다. 샘플 CSV 2개가 기대 결과와 일치했다(통합 비교 기준 97+6행).
- **활용 — 현대자동차·기아·현대모비스·현대위아·Bosch:** 현대자동차에는 회전형 HMI의 상태·화면 분리 및 가상 Replay를 차량 인터페이스 프로토타이핑에 응용할 수 있다. 기아에는 요청·ACK 정합성 및 연결 장애 시나리오를 네트워크 품질 시험 설계 방법으로 활용할 수 있다. 현대모비스에는 두 MCU의 통합 경험과 경계 시퀀스 100건을 임베디드 인터페이스 기능 검증에 연결할 수 있다. 현대위아에는 센서 입력 검증과 명시적 상태 전이를 부품 제어 SW의 시험 방법으로 응용할 수 있다. Bosch에는 공통 C++ 로직, WASM Replay, 결정론적 회귀 시험을 SIL 검증 방법으로 연결할 수 있다. CAN, AUTOSAR, 양산 ECU 검증, 구동계·로봇 운동제어, 정식 HIL 또는 ISO 26262 준수를 구현한 것은 아니다.

### 기업별 직무 연계 및 적용 근거

공개 직무 소개와 프로젝트의 구현·검증 방법을 비교한다. 해당 기업의 근무 경험, 협력 관계, 인증 또는 채용 자격 충족을 의미하지 않는다.

| 기업 / 분야 | 공개 직무 또는 사업 요구 역량 | 프로젝트 근거 및 활용 가능성 |
| --- | --- | --- |
| [삼성전자 DS — TSP총괄 S/W 개발](https://www.samsung-dsrecruit.com/recruits/job_intro/testPackage_center/softwareDev.php) | 설비 동작 시퀀스, 임베디드 제어, UI, SW 품질 및 자동화 | 각도 입력 검증, C++ 상태 전이, 요청값·적용 보고값 분리, 양방향 1,000회 시험 및 CI; 설비 조작 인터페이스와 진단 회귀 시험에 응용 |
| [삼성전자 DS — Foundry 설비기술](https://www.samsung-dsrecruit.com/recruits/job_intro/foundry/constructionTech.php) | 설비 개선, 진단·제어·분석 SW | 오류 분리, 샘플 공백 복구, 반복 시험 및 UART 진단 기록; 장비 장애 분석 방법에 응용하되 공정·수율 개선 실적은 아님 |
| ASML — 장비 SW | 장비 제어, 통합 및 시험 | C++ 입력 시험과 모듈 분리; 장비 인터페이스 및 제어 SW 검증 방법 |
| [Apple — Firmware Validation](https://jobs.apple.com/en-us/details/200644917-3401/firmware-validation-engineer) / [Bluetooth Firmware](https://jobs.apple.com/en-us/details/200667156-3543/bluetooth-firmware-engineer-wireless-technologies-ecosystems) | 무선 통합, 저수준 인터페이스, 펌웨어 오류 분석 | 보관된 BLE 호스트 시험 9건, 읽기값 불일치 거부, 세션 복구; 연결 장치 통합 및 검증에 응용하며 Bluetooth 스택 자체 개발은 아님 |
| [삼성전자 DX — 시스템·미들웨어 SW](https://www.samsung.com/sec/about-us/careers/job-fields/kr/) | 펌웨어, 그래픽스, UI, 네트워크 | RGB565 변경 타일 갱신, 호스트 전송 호출 225→15회, 프레임 260/260 일치; 임베디드 화면 및 장치 통합에 응용 |
| [현대자동차 — 직무소개](https://talent.hyundai.com/team/introduction.hc) | 인포테인먼트 및 차량 임베디드 SW | 회전형 HMI, 상태·화면 분리, CSV/WASM Replay, 가상 오류 재현; 차량 인터페이스 프로토타입 및 회귀 검증에 응용 |
| [기아 — 차량 네트워크 품질 검증(과거 채용공고, 사람인)](https://www.saramin.co.kr/zf_user/jobs/view?rec_idx=53635048) | 제어기·네트워크 품질 평가, 테스트 케이스 개발 | BLE 요청·ACK 정합성, 연결 장애 시나리오, 반복 입력 시험; SW 검증 방법에 응용하며 OTA·차량 네트워크 구현은 아님 |
| [현대모비스 — IVI MCU SW 개발](https://careers.mobis.com/jobs-view?seq=2461) / [IVI 제품 SW 검증](https://careers.mobis.com/jobs-view?seq=4106) | 임베디드 제어기 개발, 사양 기반 기능 평가 | 두 MCU 통합 프로토타입, 경계 시퀀스 100건, 가상 이벤트 20,000건, UI 16페이지; 인터페이스 및 기능 회귀 시험에 응용 |
| [현대위아 — 2026년 5월 채용 보도자료](https://www.hyundai-wia.com/pr/press_view.asp?flag=CAST&gubun=KO&keyCate=&keyField=&keyIdx=6229&keyWord=&page=1) | 모빌리티 부품 제어, 시스템 개발 및 시험 | 센서 입력 검증, 논리 상태 관리, CSV Replay 및 자동 회귀 시험; 제어 SW 검증 방법에 응용하며 구동계·로봇 운동제어 실적은 아님 |
| Bosch — 자동차 임베디드 C++ 및 SIL | 임베디드 통합, 시뮬레이션 도구 | 공통 C++ 상태 로직과 WASM Replay; HMI 소프트웨어 회귀 검증 및 장애 재현 |

위 비교의 근거는 아래 공개 V2 소스 및 보관된 통합 시험 기록이다. 장비 전용 통신, 타깃 실시간 성능, 차량 네트워크 및 기능안전 프로세스는 별도 학습·검증이 필요하다. 기아 자료는 과거 채용공고의 제3자 게시본으로 현재 지원 조건은 공식 채용 사이트에서 확인해야 한다. 현대위아 자료는 채용 보도자료이며 개별 직무의 상세 요건을 확정하는 자료는 아니다.

### 검증 근거 및 재현 경로

| 개발 역량 | 근거 및 재현 경로 | 시험 범위 |
| --- | --- | --- |
| 입력·상태 알고리즘 | [C++ 시험](releases/independent-v2/sil/tests/test_adapter.cpp), [Replay 시험](releases/independent-v2/sil/tests/test_replay.cjs), [시험 스크립트](releases/independent-v2/sil/test.sh) | 공개 V2 소프트웨어 시험 |
| 소스 기반 가상 검증 | [빌드 스크립트](releases/independent-v2/sil/build.sh), [V2 검증](releases/independent-v2/docs/VALIDATION.md) | 공개 소스 및 참조 출력 비교 |
| 자동 회귀 검증 | [Angle CI](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/runs/47955630609), [SIL·브라우저 CI](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/runs/47955630639) | 2026-12-08, `b8d8eec`에서 두 워크플로 통과 |
| LCD 최적화 및 BLE 통합 | `DEMO_UI_TEST_RESULTS.txt`, `DEMO_BLE_TEST_RESULTS.txt` | 12월 7일 보관본 호스트 시험 기록; 통합 소스 전체는 공개 대상이 아님 |
| 타깃 자원 사용량 | `MAC_UI_BUILD_EVIDENCE.txt`: ESP32-S3 RAM 80,340/327,680 B(24.5%), Flash 1,059,569/1,966,080 B(53.9%) | 제공된 빌드 로그; 런타임 최대 사용량 측정 아님 |

공개 V2의 실행은 상단 SIL 빌드 및 시험 절차를 참고한다. [아키텍처](docs/ARCHITECTURE.md), [알고리즘](docs/ALGORITHMS.md), [검증 기록](validation/VALIDATION.md)에서 설계 및 시험 범위를 확인할 수 있다. 통합본 시험과 공개 V2 CI는 서로 다른 범위이며 중복 시험 건수를 합산하지 않는다. 실물 연동은 12월 7일 성공이 보고되었으나 계측 기반 신뢰성 및 능동 모터/FOC 검증은 별도 범위다.

이 개발 방식은 시스템 펌웨어, 통신 인터페이스 검증, 센서 데이터 처리 및 연구개발 시험 자동화에도 적용할 수 있다. 산업용 통신, 실시간 계측, 타깃 장애 주입 및 HIL은 향후 학습·확장 방향이다.

### 산업 직무 참고 자료

진출 분야 분류 및 직무 참고 자료(2026-12-08). 추가 기업별 출처는 위 표에 연결했으며 과거 공고는 현재 모집을 의미하지 않는다. 채용 지원 자격 충족, 기업 소속 또는 기업의 인증을 의미하지 않는다.

- [Ajou University — ECE career fields](https://www.ajou.ac.kr/ece/introduction/career.do)
- [ASML — Computer science and software engineering](https://www.asml.com/en/careers/technical-fields/computer-science-jobs-software-engineering) · [Embedded Software Engineer](https://www.asml.com/en/careers/find-your-job/embedded-software-engineer-j00352651)
- [Apple — Firmware Validation Engineer](https://jobs.apple.com/en-us/details/200644917-3401/firmware-validation-engineer)
- [Bosch — Automotive SiL/HiL Embedded C++ Engineer](https://jobs.smartrecruiters.com/BoschGroup/744000154641689--epm-sil-hil-embedded-engineer-c-joining-bonus-)

<!-- INDUSTRIAL_APPLICATIONS_END -->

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
