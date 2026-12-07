<p align="center">
  <img src="docs/portfolio/media/accessible-dial-logo.svg" alt="Accessible Dial — White Edition" width="390" />
</p>

# Accessible Dial

[English](README.md) | 한국어

임베디드 시스템 · 분산 제어 · C++ · FreeRTOS · ESP32-S3 / ESP32 · BLE · WebAssembly

회전 입력 기반 HMI(Human–Machine Interface)로, 사용자 입력 처리와 주변장치 제어를 두 마이크로컨트롤러에 분리했다. 입력 해석의 일관성, 노드 간 상태 동기화, 화면 출력 정합성, 제한된 자원 관리, 재현 가능한 소프트웨어 검증을 주요 설계 문제로 다뤘다. 임베디드 시스템 수업 프로젝트로 소프트웨어 작성과 통합을 직접 수행했으며 공동 개발 기여 범위는 별도 기록한다. 바우하우스 기반 HMI 디자인 시스템과 시각 아이덴티티, 음향 피드백 및 홍보 콘텐츠까지 통합했다.

[웹 SIL 시뮬레이션](https://accessible-dial-white.netlify.app/) · [실물 검증](docs/HARDWARE_VALIDATION_20261207.md) · [릴리스 기록](docs/RELEASE_NOTES_20261207.md) · [개발 기여](CONTRIBUTIONS.md)

<p align="center">
  <a href="https://accessible-dial-white.netlify.app/">
    <img src="releases/2026-12-07-hardware-verified/preview/Accessible_Dial_LCD.png" alt="원형 LCD 구현 미리보기: 부팅, 조명, 조도 기록, 타이머, Blocks, 음향 안내" width="820" />
  </a>
</p>
<p align="center"><sub>원형 LCD 소프트웨어 구현 미리보기 — 클릭하면 웹 SIL 데모로 이동합니다.</sub></p>

<!-- hardware-photo-start -->
<!-- hardware-photo-end -->

## 1. 시스템 아키텍처

```mermaid
flowchart LR
  E[회전 각도 입력] --> A[ESP32-S3 Sender]
  subgraph S[송신부 펌웨어]
    A --> Q[이벤트 큐]
    Q --> F[애플리케이션 상태 머신]
    F --> D[화면 스냅샷]
    D --> L[버퍼 기반 원형 LCD]
    F <--> P[BLE 프로토콜 및 세션]
  end
  P <-->|GATT 요청 및 상태 보고| R[ESP32 Receiver]
  subgraph B[수신부 펌웨어]
    R --> O[출력 제어기]
    O --> RGB[RGB PWM]
    O --> M[LED Matrix]
    O --> Z[Buzzer]
    C[IO Cube CdS] --> R
    O --> V[출력 Readback]
    V --> R
  end
```

Sender는 애플리케이션 상태를 관리하고 회전·정지 입력을 해석하며 LCD 스냅샷과 출력 요청을 생성한다. Receiver는 주변장치를 제어하고 센서 정보·지원 기능·ACK를 반환한다. 별도의 가상 플랫폼은 일부 C++ 모듈을 WebAssembly로 컴파일해 사용하며 실물 제어와 구분한다. MQTT/Node-RED를 포함한 Receiver_v5와 exact_output은 과거 참조 경로이며 현재 BLE 연결에 필수로 거치는 단계가 아니다.

| 계층 | 담당 기능 | 구현 소스 |
|---|---|---|
| 입력 처리 | 센서 상태, 각도 경계, 잔여 이동량, 정지 입력 | [angle_input.h](releases/2026-12-07-hardware-verified/firmware/HapticKnobAutoTune/src/accessible_kit/angle_input.h), [dial_logic.h](releases/2026-12-07-hardware-verified/firmware/HapticKnobAutoTune/src/accessible_kit/dial_logic.h) |
| 애플리케이션 | 메뉴 상태, 전이, 시간 서비스, 설정, 가상 서비스 | [white_ui_core.h](releases/2026-12-07-hardware-verified/firmware/HapticKnobAutoTune/src/accessible_kit/white_ui_core.h), [AccessibleRuntime.hpp](releases/2026-12-07-hardware-verified/firmware/HapticKnobAutoTune/AccessibleRuntime.hpp) |
| 통신 | 프레이밍, 연결 epoch, 요청·응답, 세션 소유권 | [BleWire.h](releases/2026-12-07-hardware-verified/firmware/HapticKnobAutoTune/BleWire.h), [session.h](releases/2026-12-07-hardware-verified/receiver/ble_central/src/session.h) |
| 화면 | 스냅샷 기반 LCD 렌더링 및 RGB565 증분 전송 | [BufferedLCDPanel.h](releases/2026-12-07-hardware-verified/firmware/HapticKnobAutoTune/BufferedLCDPanel.h) |
| 하드웨어 추상화 | PWM 출력·readback, Matrix, 음향, 조도 | [board.h](releases/2026-12-07-hardware-verified/receiver/ble_central/src/board.h) |
| 검증 | 호스트 스텁, 통신 통합 시험, WASM·브라우저 회귀 | [시험 코드](releases/2026-12-07-hardware-verified/tests/), [BLE 시험](releases/2026-12-07-hardware-verified/receiver/ble_central/tests/), [SIL 소스](releases/2026-12-07-hardware-verified/original_web/) |

## 2. 구현 기능

| 시스템 | 기능 |
|---|---|
| 회전 HMI | 16개 화면, 89개 메뉴 라벨, 회전·정지 탐색, 감도 및 설정 |
| 조명 | 0~100% 논리 밝기 연속 제어, RGB PWM 및 ACK |
| 환경 인식 | IO Cube에 연결한 CdS 조도 센서, 선호도 미리보기, 사용자 승인, 데드밴드 |
| 시각 피드백 | 원형 LCD, 의미 기반 LED Matrix, 72픽셀 프레임 처리 |
| 청각 피드백 | Buzzer, Secret Melody, Sound Sculpture, Quiet 모드, 기능 가용성 기반 재생 |
| 서비스 | 집중·카운트다운 타이머, 스톱워치, 프리셋, 캡슐, Blocks 게임 |
| 통신 | BLE 송수신, 상태 보고, 세션 소유권 및 연결 복구 |
| 가상 플랫폼 | 브라우저 SIL, 가상 센서, 결정론적 입력 재생 |

터치 입력 및 MQTT/Node-RED 실물 연동 검증을 완료했다. 능동형 햅틱은 별도로 검증을 완료했다. 보관된 BLE 펌웨어의 모터 출력은 비활성화되어 있으며 능동 모터 구동 구현본과 구분한다.

### 2.1 HMI·UI/UX 및 제품 아이덴티티 설계

<p align="center">
  <img src="releases/2026-12-07-hardware-verified/original_web/site/assets/original-ui-board.png" alt="White Edition UI 디자인 시안" width="820" />
</p>
<p align="center"><sub>White Edition 원본 디자인 시안 — 시각 아이덴티티 및 인터페이스 상태.</sub></p>

임베디드 제어 소프트웨어와 함께 인터페이스, 사용자 조작 체계, 로고, 시청각 콘텐츠의 연출을 직접 설계하고 구현했다. White Edition은 바우하우스에서 착안한 기하학적 형태, 절제된 배경, 원색 포인트, 일관된 정보 위계를 사용한다. 이 디자인 언어를 원형 LCD, 웹 인터페이스, 조작음 및 홍보 콘텐츠에 공통으로 적용했다.

| 설계 영역 | 구현 내용 및 설계 의도 |
|---|---|
| HMI 및 인터랙션 | 메뉴 탐색, 설정값 변경, 로컬 기능에 공통 회전 조작 규칙을 적용하고, 상태에 따라 입력을 처리하며 명령 확인 상태를 표시한다. |
| UI 시스템 | 원형 LCD 레이아웃, 타이포그래피, 기하학적 아이콘, 부팅·화면 전환, 색상 위계 및 상태 기반 렌더링. |
| UX 및 다중 감각 피드백 | 시각·청각·터치 입력을 통해 선택, 경계, 확인 및 장치 상태를 전달하며 Quiet 모드로 지속적인 음향 피드백을 제한할 수 있게 구성했다. |
| 시각 아이덴티티 | Accessible Dial 로고, White Edition 색상 체계, 기하학적 구성 및 실물·웹 인터페이스의 일관된 표현. |
| 사운드 아이덴티티 | 조작음, 음계, 멜로디 및 Sound Sculpture를 구성하여 음향을 독립적인 부가 기능이 아닌 인터페이스의 일부로 구현했다. |
| 광고 및 콘텐츠 연출 | 음악과 광고용 음악의 구성, Studio Groove 홍보 영상 연출에 동일한 시각·청각적 디자인 언어를 적용했다. |
| 구현 정합성 | C++ UI 로직과 렌더링 기준을 SIL 환경에서 재사용하며, 기준 프레임 비교 및 브라우저 회귀 시험으로 실제 소프트웨어 동작을 검증한다. |

사용자 조작 요구사항을 소프트웨어 상태, 출력 렌더링 및 피드백 동작으로 연결했다. 로고와 화면, 음악 및 홍보 콘텐츠를 개별 장식 요소가 아닌 하나의 디자인 시스템으로 구성했다. 소프트웨어 아키텍처, 펌웨어·웹 통합, UI/UX, 로고 디자인, 음악·광고 콘텐츠 연출 및 검증을 직접 수행했으며 공동 개발 및 외부 요소의 기여 범위는 별도 기록한다.

**디자인 및 구현 자료:** [White Edition 디자인 시안](releases/2026-12-07-hardware-verified/original_web/site/assets/original-ui-board.png) · [LCD 미리보기](releases/2026-12-07-hardware-verified/preview/Accessible_Dial_LCD.png) · [디자인 갤러리](docs/portfolio/DESIGN_GALLERY.md) · [로고 및 웹 UI 소스](releases/2026-12-07-hardware-verified/original_web/source/index.template.html) · [바우하우스 스타일시트](releases/2026-12-07-hardware-verified/accessible/bauhaus.css) · [음향 UI](releases/2026-12-07-hardware-verified/lab/music.js) · [Studio Groove 가로 영상](releases/2026-12-07-hardware-verified/original_web/site/assets/media/studio-groove-16x9.mp4) · [Studio Groove 세로 영상](releases/2026-12-07-hardware-verified/original_web/site/assets/media/studio-groove-9x16.mp4).

## 3. 안정성 확보를 위한 설계

### 3.1 입력 무결성과 상태 머신

센서 값을 곧바로 명령으로 사용하는 대신 논리적 회전 이동량으로 변환한다. 각도 경계, 역회전, 비정상 샘플, 반회전 모호성, 시간 카운터 롤오버를 시험한다. 샘플 간격이 100ms를 초과하면 입력 기준을 재설정하여 누락된 구간의 이동량을 추정하지 않는다. 모드·프로파일 전환과 센서 이상도 회귀 시험에 포함했다.

애플리케이션은 상태 전이와 가드 조건을 기반으로 조작을 처리한다. 타이머·스톱워치·게임·조명 전이의 경계 조건을 검증하고, 조도 기반 추천은 사용자 승인 전까지 미리보기 상태로 유지한다. 출력 요청과 ACK가 확인된 출력 상태를 구분한다.

### 3.2 태스크 및 메모리 관리

32개 항목의 고정 크기 이벤트 큐와 정적 할당 FreeRTOS 애플리케이션 태스크를 사용한다. 큐는 동기화로 보호하고, 샘플이 아닌 이벤트에는 더 낮은 수용 한도를 적용한다. 큐 포화 또는 기능 사용 불가 시 오류를 반환한다. 화면 스냅샷 역시 잠금으로 보호하여 상태 처리와 화면 표현을 분리했다. 이는 코드 수준의 자원 관리이며 최악 실행시간이나 스케줄링 지연에 대한 실측 보장은 아니다.

### 3.3 BLE 프로토콜과 출력 정합성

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

- GATT 청크, 입력 라인 및 응답 버퍼의 크기를 제한하고 잘못된 입력과 프로토콜 순서를 검사한다.
- 연결 epoch와 세션 토큰으로 이전 연결과 현재 연결을 구분한다. ACK에는 요청 식별자를 사용하며 논리 출력 readback 결과를 확인한다.
- Receiver heartbeat 및 2,200ms 소유권 lease를 사용한다. 만료 시 소유권을 무효화하고 Matrix를 지우며 이전 음향을 중단한다. 음향 generation으로 이전 재생 계획의 재사용을 방지한다.
- 조도·Matrix·음향 가용성을 보고하고 연결 상태, 센서 상태, Quiet 및 다른 서비스와의 충돌 조건을 통해 재생을 제한한다.

PWM readback은 논리 출력 설정의 검증이며 실제 광량 측정과는 다르다. Lease 시간은 설정값으로 전체 복구 시간의 실측값은 아니다.

### 3.4 LCD 및 주변장치 정합성

이전·현재 240×16 RGB565 스트립을 비교하고 변경된 16×16 타일만 전송한다. 동일 화면은 재전송하지 않으며 스트립 버퍼의 기록된 메모리 사용량은 15,872바이트다. 전체 240×240 프레임버퍼 없이 불필요한 화면 지우기와 SPI 전송을 줄인다. 증분 출력과 전체 기준 렌더링을 비교하고 LCD 태스크 복구, 지연된 스냅샷, 화면 전원 상태 전환, 게임 진입·종료를 시험했다.

Matrix는 72개 논리 픽셀의 프레임을 검증하고 제한된 열 이동 보정을 지원한다. 음향 계획에는 revision/generation 검사를 적용한다. 주변장치 부재 및 연결 손실을 시험한다. 논리 범위·픽셀·버퍼 검증과 실제 파형·광량·음향 계측은 구분한다.

### 3.5 SIL 및 재현 가능한 빌드

일부 C++ 로직을 WASM으로 컴파일하고 가상 플랫폼 어댑터로 검증한다. CSV 입력 재생, 기준 렌더러 비교 및 결정론적 가상 이벤트로 상태 전이와 출력 일관성을 확인한다. 호스트 스텁을 이용해 실물 전원 인가 없이 Sender/Receiver 코드를 시험한다. GitHub Actions는 소스 기반 SIL 빌드, 코어 회귀 시험, Chromium 인터랙션 시험 및 체크섬이 포함된 정적 사이트 패키징을 수행한다. 별도의 Snapshot CI는 보관 소스 무결성과 Host/SIL 시험을 검증한다.

생성된 WASM은 현재 Git 추적에서 제외한다. 보관된 여섯 생성 파일은 복원 도구로 원본 SHA-256 목록과 대조할 수 있으며 소스 기반 빌드도 별도로 제공한다.

## 4. 검증 결과

| 시험 | 기록된 결과 |
|---|---:|
| 원본 렌더러 비교 | 193/193 PASS |
| RGB565 버퍼 프레임 | 260/260 PASS |
| 동일 LCD 프레임 | 타일 전송 0회 |
| 부팅 전송 횟수(호스트) | 기준 타일 전송 225회 대비 15회 |
| WASM 샘플 재생 | 참조 103행 PASS |
| 양방향 회전 시험 | 1,000건 PASS |
| 상태 전이·ACK 경계 | 100건 PASS |
| 조명 외 메뉴 경로 | 88개 확인(가드 포함) |
| 결정론적 가상 이벤트 | 20,000건 PASS |
| BLE 호스트 통합 시험 | 9/9 PASS |
| GitHub PR 검사, 커밋 `0a51080` | 성공 4, 실패 0, 태그 배포 작업 생략 1 |

시험 건수와 통과 결과는 검증 범위를 나타내며 현장 고장률을 의미하지 않는다. [UI 검증 로그](releases/2026-12-07-hardware-verified/DEMO_UI_TEST_RESULTS.txt), [BLE 검증 로그](releases/2026-12-07-hardware-verified/DEMO_BLE_TEST_RESULTS.txt), [Mac 빌드 기록](releases/2026-12-07-hardware-verified/MAC_UI_BUILD_EVIDENCE.txt), [CI 실행 기록](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/runs/47813239788)을 근거로 보존한다.

### 실물 검증 결과 — 2026년 12월 7일 완료

| 실물 검증 항목 | 결과 |
|---|---|
| 실측 회전 데이터, Sender 상태 머신 및 LCD 연동 | 완료 |
| RGB 광량·PWM 파형, LED Matrix 실제 픽셀 출력 | 완료 |
| Buzzer 청음 및 음향 계측 | 완료 |
| IO Cube에 연결된 CdS 조도 센서 및 터치 입력 | 완료 |
| BLE, MQTT 및 Node-RED 실물 연동 | 완료 |
| 장시간 안정성 및 사용자 접근성 평가 | 완료 |
| 능동형 햅틱 | 별도 검증 완료 |

실물 검증 결과는 개발자가 직접 수행한 시험을 기준으로 한다. 보관된 BLE 기준본과 별도로 검증한 능동형 햅틱 구현은 [실물 검증 기록](docs/HARDWARE_VALIDATION_20261207.md)에서 구분한다.

## 5. 전자공학 분야와의 연계

| 분야 | 프로젝트를 통해 구현한 설계·검증 역량 |
|---|---|
| 자동차 전장·HMI | 상태 머신, 분산 노드 동기화, 출력 확인, 타임아웃 및 기능 저하 상태 처리 |
| 반도체·장비 제어 소프트웨어 | 주변장치 인터페이스, 센서 데이터 해석, 제한된 버퍼, 진단 경로 및 재현 가능한 회귀 시험 |
| 시스템 아키텍처·펌웨어 | 계층별 책임 분리, 하드웨어 추상화, RTOS 태스크 구성, 통신 계약, 자원 절충 |
| 검증·평가 | Host/SIL 분리, 스텁 기반 오류 상황 주입, 경계 조건 시험, 기준 출력 비교, CI와 산출물 추적 |

마이크로컨트롤러 기반 연구·교육용 프로토타입이며 자동차 양산 ECU, ASIC/RTL 설계 또는 ISO 26262 인증 시스템이 아니다. 산업 분야와의 연계는 설계 및 검증 방법의 적용 가능성을 설명한 것이다.

## 6. 저장소 및 재현 방법

[12월 7일 실물 확인 기준본](releases/2026-12-07-hardware-verified/)을 현재 BLE 통합의 기준 소스로 관리한다. 이전 릴리스는 개발 이력으로 유지한다. 호스트 검증 시 전체 Git 이력을 포함해 복제한 뒤 저장소 루트에서 실행한다.

```bash
python3 tools/restore_release_wasm.py
cd releases/2026-12-07-hardware-verified
shasum -a 256 -c RELEASE_SHA256.txt
bash RUN_RELEASE_CHECKS.command
```

웹 단독 시험은 [SIL 빌드 설명](releases/2026-12-07-hardware-verified/original_web/README.md)을 참고한다. 공개 웹 시뮬레이션은 실물과 독립적이며 README 수정으로 자동 재배포되지 않는다. 검증 범위와 기여 내역은 [실물 검증](docs/HARDWARE_VALIDATION_20261207.md), [릴리스 기록](docs/RELEASE_NOTES_20261207.md), [개발 기여](CONTRIBUTIONS.md)에 기록한다.

<!-- ACCESSIBLE_DIAL_INTEGRATION_HISTORY_START -->
## 개발 이력 및 기여 범위

기준일: 2026-12-07. 기존 Accessible Dial의 회전 중심 UI와 C++ 상태 머신을 기반으로, 조원이 제공한 햅틱 공유판을 통합하고 LCD 및 BLE 시연 경로를 디버깅하였다.

| 단계 | 산출물 | 기여 및 범위 |
| --- | --- | --- |
| 중간 점검 | `AccessibleDial_Angle_Input_Porting_Kit_V2` (2026-12-05) | 본인: 기존 각도 인식 코드를 보존하는 입력 어댑터, CSV Replay, WASM/SIL 검증 및 인수인계 문서 작성·전달 |
| 조원 인수인계 | `haptic25.zip` (HAPTIC ONE — TEAM SHARE) | 조원: 각도 입력·LCD·USB/BLE 및 햅틱 참조 모델을 포함한 공유판 제공. 실제 모터 제어 원본은 미포함 |
| 소프트웨어 병합 | Accessible Dial / LCD Stability V2 | 본인: 원본 16페이지·89메뉴 복원 및 유지, LCD 버퍼링·화면 복귀 처리, 회귀 검증 |
| 통합 디버깅 | `AccessibleDial_Team_Handover_BLE_20261207` | 본인: Sender/Receiver BLE 경로 통합, Matrix 좌표 보정 기능, 음향 경로·조도 상태 처리, Arduino `word()` 식별자 충돌 13곳 수정 및 팀 전달 |

### 검증 증거 (버전별 구분)

| 검증 | 기록 |
| --- | --- |
| 중간 점검 V2 | 보관 소스 19개 일치, WASM 해시 일치, 양방향 입력 1,000회 및 가상 이벤트 20,000건 PASS |
| 12월 7일 BLE 통합판 | 원본 렌더러 193프레임, RGB565 버퍼 260프레임, 16페이지·89메뉴, 호스트 BLE 9/9 PASS |
| 타깃 빌드 | 사용자 Mac 로그 기준 Sender ESP32-S3 및 Receiver ESP32 컴파일 성공 (2/2) |
| 실물 통합 | 제공된 패키지만으로 기능별 실물 통합 및 장시간 시험 완료를 확인할 수 없음 |

V2 포팅 키트와 LCD Stability V2는 서로 다른 산출물이다. 위 수치는 중복 가능성이 있는 개별 시험이며 합산하지 않는다. 상세 근거: 각 ZIP의 `README_KR.md`, `HANDOVER_KR.md`, `TEST_RESULTS.txt`, 통합판의 `DEMO_KR.md`, `DEMO_UI_TEST_RESULTS.txt`, `DEMO_BLE_TEST_RESULTS.txt`, `TEAM_DEMO_START_KR.md`.

### 햅틱 통합 범위 및 소스 권리

조원 제공 `haptic25`의 참조 햅틱 인터페이스를 소프트웨어 통합에 사용했다. 제공본에는 실제 모터 구동·FOC·캘리브레이션이 없으며, `HapticEngine.h` 및 `MotorController.hpp`는 최신 BLE 통합판에서도 원본과 바이트 단위로 동일하다. 능동 햅틱의 실물 통합 및 안전성은 미검증이다. 조원 제공 소스의 공개·재배포는 권리자의 동의를 전제로 하며, 기존 기여와 라이선스를 유지한다.
<!-- ACCESSIBLE_DIAL_INTEGRATION_HISTORY_END -->
