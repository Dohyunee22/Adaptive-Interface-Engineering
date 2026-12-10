<p align="center">
  <img src="docs/portfolio/media/accessible-dial-logo.svg" alt="Accessible Dial — White Edition" width="390" />
</p>

# Accessible Dial

[English](README.md) | 한국어

C++ · FreeRTOS · ESP32-S3 / ESP32 · BLE · WebAssembly

회전과 정지 입력으로 조명과 메뉴를 조작하는 임베디드 시스템 수업 프로젝트다. ESP32-S3는 각도 입력과 LCD를 처리하고, ESP32는 BLE를 통해 전달된 요청에 따라 조명과 주변장치를 제어한다. 12월 7일 통합판을 기준으로 개발을 마쳤으며, 이후 회전 입력의 경계값 처리와 샘플 사이의 경로 추정을 별도의 호스트 연구(R3.1)로 진행했다.

[웹 SIL 데모](https://accessible-dial-white.netlify.app/) · 실물 검증 · [개발 기여](CONTRIBUTIONS.md) · [R3.1 연구 코드](research/accessible-dial-r31-20261210/README.md)

## 1. 시스템 구성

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

Sender는 회전량을 계산하고 메뉴 상태, LCD 화면 및 출력 요청을 갱신한다. Receiver는 RGB PWM, LED Matrix, Buzzer와 CdS 조도 센서를 관리한다. 기존 MQTT/Node-RED 경로는 별도 참조 구현이며, 현재 BLE 통신에 필요한 중간 단계는 아니다.

| 구분 | 구현 소스 |
|---|---|
| 각도 입력 및 잔여량 | angle_input.h, dial_logic.h |
| 메뉴 및 상태 전이 | white_ui_core.h, AccessibleRuntime.hpp |
| BLE 및 세션 | BleWire.h, session.h |
| LCD | BufferedLCDPanel.h |
| 수신부 출력 | board.h |

## 2. 조작과 화면

![White Edition UI 디자인](releases/independent-v2/docs/assets/original-ui-board.png)

White Edition의 원형 LCD와 웹 화면에는 바우하우스에서 착안한 기하학적 아이콘과 색상을 적용했다. 메뉴 이동, 값 변경, 선택을 같은 회전·정지 조작 방식으로 처리한다. 선택 및 출력 상태는 화면과 조작음으로 전달하며 Quiet 모드에서 음향을 제한할 수 있다.

| 기능 | 구현 내용 |
|---|---|
| 회전 UI | 16개 화면, 89개 메뉴 라벨, 감도 설정 |
| 조명 | 0~100% 논리 밝기, RGB PWM, 출력 확인 |
| 조도 | CdS 센서, 추천값 미리보기 및 사용자 승인 |
| 주변장치 | LED Matrix 72픽셀, Buzzer, Sound Sculpture, Secret Melody |
| 로컬 서비스 | 집중·카운트다운 타이머, 스톱워치, 프리셋, 캡슐, Blocks |
| SIL | 가상 센서, CSV 입력 재생, 브라우저 인터페이스 |

[디자인 갤러리](docs/portfolio/DESIGN_GALLERY.md) · 웹 UI 소스 · 스타일시트 · 음향 UI · Studio Groove 가로 영상 · 세로 영상

<img src="docs/portfolio/media/white-studio-banner.svg" alt="Accessible Dial — White Studio" width="360" />

[![SIL build](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/workflows/portfolio-web-regression.yml/badge.svg?branch=portfolio-clean-20261207-220617)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/workflows/portfolio-web-regression.yml)

[![Angle input tests](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/workflows/angle-input-porting.yml/badge.svg?branch=portfolio-clean-20261207-220617)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/workflows/angle-input-porting.yml)

<a href="https://accessible-dial-white.netlify.app/">
  <img src="docs/portfolio/media/sil-light-preview.png" alt="가상 다이얼, LCD 및 밝기 제어 화면" width="680" />
</a>

```mermaid
flowchart LR
    I[회전 입력] --> A[입력 어댑터]
    A --> C[C++ 상태 머신]
    C --> L[LCD / 로컬 기능]
    C -->|MQTT 요청| R[Receiver]
    R -->|상태 응답| C
    C -. 공통 모듈 .-> W[WASM / SIL]
```

## 3. 펌웨어 설계

### 입력 처리 및 태스크

각도 경계, 역회전, 비정상 샘플과 반회전 모호성을 처리한다. 기존 입력 처리부는 샘플 간격이 100ms를 초과하면 기준을 다시 설정한다. 애플리케이션은 32개 항목의 고정 크기 이벤트 큐와 정적 할당 FreeRTOS 태스크를 사용한다. 상태 처리와 화면 출력은 스냅샷으로 분리하고 큐와 스냅샷은 잠금으로 보호한다.

### BLE 요청과 확인

```mermaid
sequenceDiagram
  participant S as Sender
  participant R as Receiver
  participant O as 출력 제어기
  R->>S: 장치 식별, 역할, 세션 개설
  R->>S: 애플리케이션 상태 조회
  S-->>R: 세션, 요청 ID, 목표값
  R->>O: 밝기 적용
  O-->>R: PWM Readback
  alt 목표값 일치
    R->>S: 세션 및 요청 ID와 ACK
    S-->>R: ACK 승인 또는 거절
  else 목표값 불일치
    Note over R,O: 성공 ACK 미전송
  end
  R->>S: Heartbeat 및 센서·지원 기능 보고
```

출력 요청값과 수신부가 확인한 값은 별도로 관리한다. 세션 토큰, 연결 epoch, 요청 ID가 일치해야 ACK를 처리한다. 수신부 소유권 lease는 2,200ms이며 만료 시 Matrix와 음향을 정리한다. PWM readback은 출력 설정값의 확인으로, 실제 광량 측정과는 다르다.

### LCD 출력

240×16 RGB565 스트립을 비교해 변경된 16×16 타일만 전송한다. 스트립 버퍼의 기록된 메모리 사용량은 15,872바이트다. 호스트 시험에서 동일 프레임은 전송하지 않았고, 부팅 시 전송 횟수는 기준 225회에서 15회로 줄었다. Matrix 열 위치 보정과 화면 전원 전환, 음향 재생 상태도 시험했다.

## 4. 회전 입력 연구 (R3.1)

2026.12.10. 최대 밝기에서 증가 방향으로 더 회전한 뒤 반대로 돌릴 때, 남은 회전량 때문에 감소 입력의 반영이 늦어질 수 있었다. 이를 보정한 EndpointSync를 호스트에서 시험했다. 이후 관측값만으로 결정할 수 없는 샘플 사이의 회전 경로와 움직임 분류를 검토했다.

| 모델 | 처리 내용 |
|---|---|
| EndpointSync | 경계에서의 잔여량 및 목표값 동기화 보정 |
| R1 / PathConsensus | 관측 오차와 이동량 상한을 가정해 가능한 상태·경로 추적 |
| Q-Intent | 4×4 복소수 밀도 행렬로 정지·미세 회전·빠른 회전·반복 반전 분류 |
| TimedObserver | 관측 간격 차이를 25ms 창으로 정규화 |
| VirtualPolicy | 후보가 일치할 때만 가상 판정, 모호하거나 계산 한계에 도달하면 보류 또는 기준 기록 참조 |

R3.1은 EndpointSync 보정본을 포함한 호스트 재생 기록을 분석한다. 기존 실물 펌웨어와 웹 데모에는 신규 연구 모델을 이식하지 않았다. Q-Intent는 일반 CPU에서 실행되는 양자정보이론 응용 모델이며, 실제 양자컴퓨터를 사용하지 않는다.

[연구 개요](docs/research/accessible-dial-r31/OVERVIEW_KR.md) · [기술 해설](research/accessible-dial-r31-20261210/ENGINEERING_GUIDE_KR.md) · [소스 및 시험](research/accessible-dial-r31-20261210/README.md)

## 5. 검증 기록

### 12월 7일 통합판

| Host/SIL 시험 | 기록된 결과 |
|---|---:|
| 원본 렌더러 / RGB565 프레임 비교 | 193/193 · 260/260 |
| WASM 샘플 재생 | 103행 일치 |
| 양방향 입력 / 상태 전이·ACK 경계 | 1,000건 · 100건 |
| 조명 외 메뉴 경로 | 88개 확인(가드 포함) |
| 결정론적 가상 이벤트 | 20,000건 PASS |
| BLE 호스트 통합 | 9/9 |
| Sender / Receiver 타깃 컴파일 | Mac 기록 2/2 |

개발자 실물 검증 기록에는 회전 입력·LCD, RGB/PWM, Matrix, Buzzer, CdS, 터치, BLE·MQTT/Node-RED 연동과 장시간 동작 및 접근성 평가가 포함된다. 시험별 계측 원자료는 공개된 기록의 범위에서 확인할 수 있다. 능동형 햅틱은 별도 구현에서 검증했다고 기록되어 있으며, 보관된 BLE 펌웨어는 모터 출력이 비활성화되어 있다. 이 기준본의 능동 모터 통합이나 안전성 시험으로 해석하지 않는다.

UI 시험 로그 · BLE 시험 로그 · Mac 빌드 · 실물 검증 기록

### 12월 10일 연구판

| 호스트 시험 | 결과 |
|---|---:|
| EndpointSync / R1 / R3.1 단위 시험 | 17/17 · 12/12 · 16/16 |
| R2 밀도 행렬 갱신 검사 | 2,000회 |
| 축소 경로 / 시간 정규화 비교 | 2,592건 · 126건 |
| 통합 재생 및 기준 재생 일치 | 18/18 |
| 비정상 데이터 거부 / 관찰기 오류 복구 | 4/4 · 90/90 |

전체 연구 패키지의 호스트 기록이며 위 12월 7일 시험과 중복되는 회귀 시험은 합산하지 않았다. 90개 연구 문맥 중 48개에서 경로 판정을 중단했다. 결맞음을 유지하거나 제거해도 2,340개 분류의 최대 점수 클래스와 가상 목표값에 차이가 없었다. 따라서 양자 표현의 추가 제어 효과나 사용자 의도 추정 정확도는 아직 확인되지 않았다.

## 6. 재현 방법

기존 통합판의 Host/SIL 시험은 기준 소스와 웹 빌드 설명을 참고한다.

현재 브랜치에는 12월 7일 재현에 필요한 파일이 모두 남아 있지 않다. 보관 소스 링크는 이전 커밋을 가리킬 수 있다.

R3.1 공개 Python 모델의 독립 시험은 저장소 루트에서 다음과 같이 실행한다.

```bash
cd research/accessible-dial-r31-20261210
bash RUN_MODEL_TESTS.command
```

전체 C++ 통합 재생은 별도 호스트 패키지의 스텁과 기록이 필요하다. README 수정은 기존 웹 데모를 재배포하지 않는다. 릴리스 기록

## 7. 개발 이력 및 기여

| 단계 | 기여 및 범위 |
|---|---|
| 12월 5일 · 포팅 키트 V2 | 본인: 각도 입력 어댑터, CSV Replay, WASM/SIL 시험 및 인수인계 |
| 조원 공유판 `haptic25.zip` | 조원: 각도 입력, LCD, USB/BLE 및 참조 햅틱 인터페이스 제공. 실제 모터 제어 원본 미포함 |
| LCD Stability V2 | 본인: 원본 16화면·89메뉴 복원, LCD 버퍼링 및 화면 복귀 처리 |
| 12월 7일 · BLE 통합 | 본인: 송수신 통합, Matrix 좌표 보정, 음향·조도 처리, `word()` 충돌 13곳 수정 및 팀 전달 |
| 12월 10일 · R3.1 | 기존 통합판을 바탕으로 AI 지원을 활용한 후속 호스트 연구 및 검증 |

소프트웨어 아키텍처, UI/UX, 로고, 음향·홍보 콘텐츠 작업과 공동개발 범위는 [기여 기록](CONTRIBUTIONS.md)에 명시한다. 조원 제공 소스의 권리와 기존 라이선스는 유지한다. `HapticEngine.h`, `MotorController.hpp`는 보관 BLE 통합판에서 공유판 원본과 동일하다.

<!-- ACCESSIBLE_DIAL_SOURCE_INDEX_START -->
## 소스 및 검증 자료

현재 브랜치 또는 이전 공개 커밋에 존재하는 파일로 연결한다. BLE 통합판과 R3.1 호스트 연구는 별도 구현이다.

| 구분 | 자료 |
|---|---|
| Sender · input / 입력 | [angle_input.h (이전 커밋)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/c15c62e625afd09840a93e35e6aee27edafa7dcd/releases/2026-12-07-hardware-verified/firmware/HapticKnobAutoTune/src/accessible_kit/angle_input.h) · [dial_logic.h (이전 커밋)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/c15c62e625afd09840a93e35e6aee27edafa7dcd/releases/2026-12-07-hardware-verified/firmware/HapticKnobAutoTune/src/accessible_kit/dial_logic.h) · [AngleReplay.hpp (이전 커밋)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/c15c62e625afd09840a93e35e6aee27edafa7dcd/releases/2026-12-07-hardware-verified/firmware/HapticKnobAutoTune/src/accessible_kit/AngleReplay.hpp) |
| Sender · application / 상태 처리 | [AccessibleApp.cpp (이전 커밋)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/c15c62e625afd09840a93e35e6aee27edafa7dcd/releases/2026-12-07-hardware-verified/firmware/HapticKnobAutoTune/AccessibleApp.cpp) · [AccessibleRuntime.hpp (이전 커밋)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/c15c62e625afd09840a93e35e6aee27edafa7dcd/releases/2026-12-07-hardware-verified/firmware/HapticKnobAutoTune/AccessibleRuntime.hpp) · [white_ui_core.h (이전 커밋)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/c15c62e625afd09840a93e35e6aee27edafa7dcd/releases/2026-12-07-hardware-verified/firmware/HapticKnobAutoTune/src/accessible_kit/white_ui_core.h) |
| BLE / LCD / Receiver | [BleWire.h (이전 커밋)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/c15c62e625afd09840a93e35e6aee27edafa7dcd/releases/2026-12-07-hardware-verified/firmware/HapticKnobAutoTune/BleWire.h) · [BufferedLCDPanel.h (이전 커밋)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/c15c62e625afd09840a93e35e6aee27edafa7dcd/releases/2026-12-07-hardware-verified/firmware/HapticKnobAutoTune/BufferedLCDPanel.h) · [session.h (이전 커밋)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/c15c62e625afd09840a93e35e6aee27edafa7dcd/releases/2026-12-07-hardware-verified/receiver/ble_central/src/session.h) · [board.h (이전 커밋)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/c15c62e625afd09840a93e35e6aee27edafa7dcd/releases/2026-12-07-hardware-verified/receiver/ble_central/src/board.h) |
| UI / Web / Media | [index.template.html (이전 커밋)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/c15c62e625afd09840a93e35e6aee27edafa7dcd/releases/2026-12-07-hardware-verified/original_web/source/index.template.html) · [bauhaus.css (이전 커밋)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/c15c62e625afd09840a93e35e6aee27edafa7dcd/releases/2026-12-07-hardware-verified/accessible/bauhaus.css) · [music.js (이전 커밋)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/c15c62e625afd09840a93e35e6aee27edafa7dcd/releases/2026-12-07-hardware-verified/lab/music.js) · [studio-groove-16x9.mp4 (이전 커밋)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/c15c62e625afd09840a93e35e6aee27edafa7dcd/releases/2026-12-07-hardware-verified/original_web/site/assets/media/studio-groove-16x9.mp4) · [studio-groove-9x16.mp4 (이전 커밋)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/c15c62e625afd09840a93e35e6aee27edafa7dcd/releases/2026-12-07-hardware-verified/original_web/site/assets/media/studio-groove-9x16.mp4) · [DESIGN_GALLERY.md](docs/portfolio/DESIGN_GALLERY.md) |
| Validation / 검증 | [DEMO_UI_TEST_RESULTS.txt (이전 커밋)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/c15c62e625afd09840a93e35e6aee27edafa7dcd/releases/2026-12-07-hardware-verified/DEMO_UI_TEST_RESULTS.txt) · [DEMO_BLE_TEST_RESULTS.txt (이전 커밋)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/c15c62e625afd09840a93e35e6aee27edafa7dcd/releases/2026-12-07-hardware-verified/DEMO_BLE_TEST_RESULTS.txt) · [MAC_UI_BUILD_EVIDENCE.txt (이전 커밋)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/c15c62e625afd09840a93e35e6aee27edafa7dcd/releases/2026-12-07-hardware-verified/MAC_UI_BUILD_EVIDENCE.txt) · [HARDWARE_VALIDATION_20261207.md (이전 커밋)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/c15c62e625afd09840a93e35e6aee27edafa7dcd/docs/HARDWARE_VALIDATION_20261207.md) · [INTEGRATION_VALIDATION_20261207.md](docs/INTEGRATION_VALIDATION_20261207.md) · [RECEIVER_HARDWARE_VALIDATION.md](docs/portfolio/RECEIVER_HARDWARE_VALIDATION.md) · [RELEASE_NOTES_20261207.md (이전 커밋)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/c15c62e625afd09840a93e35e6aee27edafa7dcd/docs/RELEASE_NOTES_20261207.md) |
| R3.1 | [ENGINEERING_GUIDE_KR.md](research/accessible-dial-r31-20261210/ENGINEERING_GUIDE_KR.md) · [consensus.py](research/accessible-dial-r31-20261210/research/rotary_consensus/src/consensus.py) · [qintent.py](research/accessible-dial-r31-20261210/research/qintent/src/qintent.py) · [models.py](research/accessible-dial-r31-20261210/research/r31/models.py) · [RUN_MODEL_TESTS.command](research/accessible-dial-r31-20261210/RUN_MODEL_TESTS.command) |

[이전 상세 README](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/8efcaca4f6aaa23603cd127ed52b5ffe35f2af67/README_KR.md)

<!-- ACCESSIBLE_DIAL_SOURCE_INDEX_END -->
