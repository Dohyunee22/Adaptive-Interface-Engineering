# Accessible Dial — Angle Input Porting Kit V2 (offline SIL)

갱신: 2026-12-05 | 최신 인수인계 기준 커밋 `07b6619edff17eb80e85e968e66c31c7c2f6100b` (제공된 Git 로그 기준). 이 커밋은 실물 검증 기록과 시험 도구를 추가한 문서/도구 업데이트이며 기존 펌웨어는 변경하지 않았다고 기록되었습니다. 이 ZIP의 C++ 스냅샷은 `sil-v1.1.0` 보관본과 대조했으며 최신 원격 전체 소스의 별도 검증은 아닙니다.

**먼저 [인수인계 안내](HANDOVER_KR.md)를 읽어 주세요.** REAL CUBE는 최종 범위에서 제외하며 CdS 조도 센서는 추후 검증합니다.

목적: 이미 성공한 각도 인식 코드를 수정하지 않고, 그 코드에서 얻은 각도 기록을 기존 Accessible Dial C++ UI 상태 머신에 연결하여 문제를 분리합니다. 기존 센서/보드 프로그램을 덮어쓰는 펌웨어가 아닙니다. 모터, 드라이버, 전원 및 실제 출력 제어는 포함하지 않습니다. 물리 장치 통합은 실험 담당 지도자와 함께 별도 검증이 필요합니다.

## 1. 먼저 확인 (보드 없이 PC에서)
Node.js가 설치된 PC에서 ZIP을 풀고 폴더 안에서 다음을 실행합니다. WASM이 포함되어 있으므로 기본 재생에는 컴파일러가 필요 없습니다.

```bash
bash test.sh
node replay.cjs samples/synthetic_timer_raw12.csv raw12 normal > result.csv
node replay.cjs samples/synthetic_wrap_degrees.csv degrees normal
```

`test.sh`는 native C++ 컴파일러가 있으면 입력 어댑터 시험도 실행합니다. macOS 및 Linux 명령 예시이며 Windows에서는 Node 명령을 개별 실행할 수 있습니다. `build.sh`는 WASM 대상 clang++ 및 wasm-ld가 설치된 환경에서만 사용합니다. 기존 GitHub/Netlify 파일에는 아무 변경도 하지 않습니다.

## 2. 각도 기록 계약
이미 얻은 각도 데이터(실측 로그 또는 저장된 샘플)를 `ms,angle,valid` 헤더의 CSV로 변환합니다. `ms`는 순서대로 증가하는 uint32 범위의 상대 밀리초, `angle`은 `raw12`이면 0–4095의 정수, `degrees`이면 0 이상 360 미만의 도 단위 수치입니다. 다른 센서 해상도는 해당 센서의 확인된 변환 규칙으로 도 단위 기록을 사용합니다. `valid=1`은 기존 코드가 유효하다고 판정한 샘플, `valid=0`은 실패한 샘플(각도 칸 비워도 됨)입니다. 실제 유효성 판정을 생략하지 않습니다. 파일 안의 샘플은 모두 합성 데이터입니다.

```csv
ms,angle,valid
0,350,1
50,25,1
100,340,1
150,,0
200,80,1
```

```bash
node replay.cjs my_angle_log.csv degrees normal > my_result.csv
```

12비트 원시값이라면 `degrees` 대신 `raw12`, 반대 방향 판정이 필요한 경우 오프라인 비교용으로 `normal` 대신 `reverse`를 사용합니다. 예시는 실물에 대한 보정값이 아닙니다. 연속 기록에서 100ms를 초과하는 간격은 원래 AngleInput 규칙에 따라 재기준 설정으로 처리됩니다. 같은 시각/역순 시각, 유효하지 않은 수치, 범위 밖 각도는 CSV에서 오류로 보고합니다. 실제 타임스탬프 래핑이 포함된 로그는 상대 시간으로 다시 표현한 뒤 재생합니다.

## 3. 소프트웨어 연결 구조
기존 각도 인식 결과 → AngleInput / DialLogic → 각도 입력 이벤트 → 원본 RotaryUI/WhiteUI C++ 상태 머신 → 가상 화면 상태 및 가상 ACK.

`include/angle_port.h`의 `AnglePort::Adapter`는 소프트웨어 입력 계약용 독립 헤더입니다. `sample(raw, ms, valid, brightness, step, reverse)`가 `Event{status, clicks, motion}`을 반환합니다. `Status::Baseline`은 기준점 설정이며 입력 이벤트 없음, `Invalid`는 무효 상태, `Tracking`은 유효 추적입니다. `clicks`는 논리적 방향/증분이며 물리 출력값이 아닙니다. `motion`은 원본 소프트웨어의 움직임/정지 판정 기준에 맞춘 표시용 이벤트입니다. 이 API는 보드 및 모터 코드와 무관하며, PC 테스트에서 사용하는 예시는 `tests/test_adapter.cpp`에 있습니다. 원본 C++ 모듈이 이미 있는 프로젝트에서는 이 패키지의 복사본과 동시에 중복 include하지 않습니다.

원본 기준 경로: `hardware-handover/firmware/AccessibleDial/Sender_v3/include/angle_input.h`, `dial_logic.h`, `calm_input.h`, `rotary_ui.h`. Sender의 `AngleInput::update`와 `rotate(clicks)`는 기존 소프트웨어의 입력 경계입니다. 전체 `main.cpp`를 교체하는 대신 담당자가 이 경계와 조원의 코드가 제공하는 각도 단위, 방향, 타임스탬프, 유효성 계약을 대조할 수 있도록 제공합니다. 이 ZIP 자체는 실제 Sender에 플래시하거나 모터를 구동하는 용도가 아닙니다.

## 4. 결과 해석
`status`: baseline/tracking/invalid, `clicks`: 논리적 증분, `motion`: 움직임 감지, `page`: 실제 C++ 모델의 페이지, `editing`: 편집 상태, `requested_virtual`/`applied_virtual`: 가상 요청/적용 밝기, `timer_running`, `stopwatch_running`, `game_phase`: 가상 서비스 상태. 요청과 적용의 차이는 가상 통신 모델의 ACK 처리에 따른 것이며 물리 LED나 모터의 상태를 뜻하지 않습니다.

정상 샘플 입력인데 `clicks=0`이 계속되는 경우: 입력 단위, 샘플 간격, 방향/잔여 각도 누적, 편집 상태를 비교합니다. `clicks`가 생성되나 `page`가 바뀌지 않는 경우: 기존 UI의 입력 제한, 편집/타이머/게임 잠금 및 확인 상태를 점검합니다. 샘플 누락 시에는 의도적으로 이벤트를 발생시키지 않습니다. 이 재생기는 실제 보드의 스케줄러 및 통신 타이밍을 재현하지 않으므로 하드웨어에서 동일한 결과를 보장하지 않습니다.

## 5. 다음 단계에서 필요한 자료
조원 쪽의 현재 성공한 각도 읽기 코드(센서 관련 부분), 사용 센서 이름과 출력 단위, 실제 출력 로그 일부, 프로젝트 컴파일 오류 또는 동작 실패 지점. 보드/통신 설정이 서로 다를 수 있으므로 확인 없이 특정 핀이나 하드웨어 초기화 코드를 덮어쓰지 않습니다.

## 6. 구성 및 검증
- `include/`: 원본 각도 처리 모듈 + 새 입력 전용 어댑터.
- `simulation/`: 기존 원본 가상 브리지 및 공통 헤더 스냅샷 + 오프라인 angle replay 확장 및 WASM.
- `tests/`: 입력 어댑터, 전체 가상 상태 전환, 기존 코어 테스트 5종.
- `samples/`: 합성 데이터 및 실제 생성된 기대 출력 CSV.
- `TEST_RESULTS.txt`: 이 패키지에 대해 수행한 테스트 출력.

원본 출처는 대화에 제공된 Final Verified GitHub Bundle과 Source Ownership 업데이트의 헤더 매핑입니다. bridge.cpp의 Git blob `3c831869d07e95c8cb1295f9c97f656fbb0091cc`, white_ui_core.h의 `47457347a079846bf945f9fff28dee806e8e85c8`, 검토한 Sender main.cpp의 `11639612fd7e8322b77c95381518fe2889c0e430`는 사용자 제공 Git 로그와 일치합니다. 이 패키지는 독립 SIL 확장이며 sil-v1.1.0 공식 릴리스의 교체물이 아닙니다. 최신 원격 저장소 전체를 직접 복제한 것이 아니고 조원의 실제 코드는 미확보 상태입니다. 이 패키지 자체에서는 물리 테스트, 대상 보드 컴파일/업로드, 브라우저 전체 검증을 실시하지 않았습니다. 별도로 수행한 Receiver 실물 진단 및 양 타깃 컴파일 증거는 `docs/portfolio/RECEIVER_HARDWARE_VALIDATION.md`에서 확인할 수 있습니다.
