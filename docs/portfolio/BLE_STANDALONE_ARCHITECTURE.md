# Standalone BLE Architecture & Response-Latency Analysis

[한국어](#한국어) · [English](#english)

## English

### Architecture and design rationale

The 2026-12-07 BLE integration baseline uses direct ESP32-to-ESP32 communication. The ESP32-S3 Sender advertises `HapticDial-V2` as a GATT peripheral/server; the ESP32 Receiver scans, connects and acts as the central/client. The Receiver writes to the command characteristic and subscribes to response notifications. USB is used for power, firmware upload and serial diagnostics, not as the inter-MCU control transport. The BLE path does not require a Wi-Fi connection, MQTT broker, Node-RED or a web server. MQTT/Node-RED belongs to the earlier development path; browser SIL is a separate virtual validation environment, not a physical BLE client.

```mermaid
sequenceDiagram
    participant S as Sender / GATT server
    participant R as Receiver / GATT client
    participant O as PWM output controller
    R->>S: APP ID / APP ROLE KEPLER / APP RXSTATUS
    R->>S: APP RXOPEN token actual
    S-->>R: OK APP RX
    R->>S: APP RXSTATUS
    S-->>R: APPRX session, request, target (selected fields)
    R->>O: apply(target)
    O-->>R: apply result and readback
    alt Apply succeeds and readback equals target
        R->>S: APP RXACK owner request target
        S-->>R: OK APP RX (accepted)
    else Apply or readback fails
        Note over R,O: No successful application ACK; service fails
    end
```

The diagram abbreviates the actual exchanges. Heartbeat, sensor, capability, music, notes and Matrix requests are handled separately. Application-level acknowledgement follows output application and logical readback, rather than merely accepting a received packet. Session ownership, connection epoch and request identity protect state consistency. Logical PWM readback is not a measurement of light output, current or torque.

### Timing parameters and potential bottlenecks

| Parameter | Baseline code setting | Meaning |
|---|---:|---|
| Receiver `centralTask()` | 32 ms | Delay after a successful service iteration; not a fixed 32 ms polling period |
| `Radio::ask()` | 950 ms | Response wait limit after command writes; not end-to-end latency |
| `Session::ping()` | 375 ms | Normal heartbeat minimum interval; forced pings and acknowledged requests affect timing |
| `Session::sensors()` | 650 ms | Normal sensor-report minimum interval; forced reports are possible |
| `Session::music()` | 135 ms | Capability-gated music query interval |
| `Session::pixels()` | 140 ms | Matrix query rate-limit condition |
| `BleWire.h` | 20 / 96 / 1216 B | Chunk size / command-line buffer / Sender reply buffer |

These are implementation settings in the archived integration baseline, not measured performance or guaranteed scheduling intervals. The connection setup also requests BLE connection parameters; the negotiated connection interval must be checked on real devices. Synchronous GATT requests and replies, input filtering, event-queue processing, state guards and LCD rendering may all contribute to latency. Local UI lag should be distinguished from remote output confirmation lag.

### Next validation step

Record timestamps at valid angle sampling, UI event admission, state transition, LCD update completion, request publication, Receiver output application and accepted ACK. Use a common measurement reference or measure each board's local intervals separately. Compare repeated runs under identical input conditions and report median, p95, maximum and failures. Preserve intentional dwell selection, stale-response rejection, session ownership and output-readback checks. Do not infer faster operation merely from reduced delay constants. No new latency measurements or optimization results are claimed here.

## 한국어

### 독립형 분산 제어 구조

2026-12-07 BLE 통합 기준본은 ESP32-S3 Sender가 `HapticDial-V2` GATT 서버로 광고하고 ESP32 Receiver가 클라이언트로 검색·연결하는 구조이다. Receiver는 명령 characteristic에 WRITE하고 응답 characteristic의 NOTIFY를 구독한다. 두 MCU의 제어 데이터는 BLE로 전달하며 USB는 전원 공급·펌웨어 업로드·시리얼 진단에 사용한다. **최종 BLE 경로에는 MQTT 브로커, Node-RED, Wi-Fi 또는 웹 서버가 필요하지 않다.** 초기 MQTT 개발 경로와 브라우저 SIL은 별도로 구분한다.

상단 시퀀스는 장치 식별, 세션 개설, 상태 조회, 목표값 전달, 출력 적용, 논리 readback, ACK 검증의 주요 교환을 축약한 것이다. `apply()`가 실패하거나 `read()`가 목표값과 불일치하면 성공 ACK를 보내지 않는다. Sender의 세션·요청 ID·목표값 검증 이후에 확인 상태가 확정된다. 연결 epoch 및 세션 소유권으로 이전 연결의 상태를 구분한다. PWM readback은 논리 출력값 확인이며 실제 광량·전류·토크 측정이 아니다.

### 응답 지연 분석

| 항목 | 기준본 설정 | 해석 |
|---|---:|---|
| Receiver 서비스 실행 후 대기 | 32 ms | 서비스 수행 시간이 추가되므로 고정 조회 주기가 아님 |
| BLE 응답 수신 대기 제한 | 950 ms | 명령 쓰기 이후 응답 대기 제한, 종단 간 지연이 아님 |
| Heartbeat | 375 ms | 정상 최소 간격, 강제 호출 및 ACK에 따른 변동 가능 |
| 센서 보고 | 650 ms | 정상 최소 간격, 강제 보고 가능 |
| 음악 상태 조회 | 135 ms | 지원 기능 확인 후 조회 |
| Matrix 조회 | 140 ms | 조회 간격 제한 조건 |
| 프레이밍·버퍼 | 20 / 96 / 1216 B | 청크·명령 입력 라인·Sender 응답 버퍼 |

실제 응답 지연은 센서 샘플링, 입력 필터링, 이벤트 큐, 상태 머신 전이, LCD 렌더링, GATT 조회 및 ACK까지 분리하여 측정해야 한다. 위 수치는 보관 코드 설정이며 실제 지연 측정값이 아니다. LCD 증분 전송 최적화 결과와 전체 조작 응답 시간도 별개이다.

### 향후 검증 방향

유효 회전각 수신 → UI 이벤트 등록 → 상태 전이 → LCD 갱신 완료 및 요청 생성 → Receiver 출력 적용 → ACK 승인 시점을 기록한다. 서로 다른 MCU의 시각을 직접 빼려면 공통 기준이 필요하므로, 공통 측정 기준 또는 각 보드의 로컬 구간 측정을 사용한다. 동일 조건 반복 시험의 중앙값·p95·최대값과 실패 건수를 비교한다. 의도적인 dwell 조작 규칙 및 세션·요청 ID·출력 readback 검증은 유지한다. 새로운 지연 개선 성과나 물리 계측 결과는 주장하지 않는다.

## Provenance / 근거 및 범위

- Archived 2026-12-07 integration baseline: `firmware/HapticKnobAutoTune/BleRadio.h`, `BleWire.h`, `BleAppCommands.hpp`; `receiver/ble_central/src/main.cpp`, `session.h`, `settings.h`, `board.h`.
- This note describes that baseline; it does not assert that every archived source file is publicly distributed or that a later team firmware uses the same settings.
- Existing contribution records, source rights and redistribution conditions remain unchanged. No source code or team archives are added by this documentation update.
