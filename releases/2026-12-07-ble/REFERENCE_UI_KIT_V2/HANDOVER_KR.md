# Accessible Dial — 각도 입력 통합 인수인계 V2

2026-12-05 / 기존 포팅 키트 보완판

## 1. 기준 및 범위
- GitHub: https://github.com/Dohyunee22/Adaptive-Interface-Engineering
- 최신 전달 기준: `07b6619edff17eb80e85e968e66c31c7c2f6100b` (제공된 로컬·원격 일치 로그).
- 실물 시험 당시 빌드 기준: `b8a3576`.
- 오프라인 C++ 스냅샷은 보관된 `sil-v1.1.0` 소스와 파일별 대조했습니다(`SOURCE_PROVENANCE.tsv`). 최신 원격 전체 소스의 별도 검증은 아닙니다.
- 기존 조원 각도 인식 코드를 보존합니다. 본 키트는 독립 SIL 검증용이며 센서 초기화나 실제 출력/모터 제어를 대체하지 않습니다. 물리 통합은 담당 지도자와 별도로 검증합니다.

## 2. 독립 시험 방법
ZIP을 풀고 해당 폴더에서 `bash test.sh`를 실행합니다. Node.js가 필요하며 C++ 컴파일러가 없으면 native 시험은 SKIP됩니다. WASM은 포함되어 있고 선택적으로 `bash build.sh`로 재빌드할 수 있습니다(wasm32 clang++ 및 wasm-ld 필요).

```bash
node replay.cjs samples/synthetic_wrap_degrees.csv degrees normal
node replay.cjs samples/synthetic_timer_raw12.csv raw12 normal > result.csv
```

실제 기록은 `ms,angle,valid` CSV로 준비합니다. 증가하는 상대 밀리초, 각도 단위 `degrees`(0 이상 360 미만) 또는 확인된 12비트 `raw12`(0~4095), valid는 기존 센서 코드의 유효성 판정입니다. 합성 예제를 실측값으로 간주하지 않습니다.

```bash
node replay.cjs my_angle_log.csv degrees normal > my_result.csv
node replay.cjs my_angle_log.csv degrees reverse > my_reverse_result.csv
```

기존 각도 기록 → `AnglePort::Adapter::sample()` → `status/clicks/motion` → 기존 UI C++ 상태 머신 → 가상 상태/ACK. 무효 또는 재기준 샘플에서는 증분을 발생시키지 않습니다. 100ms 초과 간격, 방향/프로파일 변경 시 재기준 설정, 반회전 모호성 거부를 적용합니다. 원본 Sender에 이미 `AngleInput::update`와 `rotate(clicks)` 경계가 있으므로 별도 어댑터를 중복 적용하지 않습니다. 정확한 통합 방법은 실제 센서 출력 계약과 조원 코드 확인 후 결정합니다.

## 3. 현재 검증 상태

| 항목 | 판정 |
|---|---|
| 조원 각도 인식 | 성공했다고 전달받음; 실제 코드/기록 미확보 |
| 각도 어댑터 / UI 상태 머신 | 합성 입력·회귀 시험 통과 |
| 실측 각도 CSV 재생 | 미검증 |
| Sender ESP32-S3 / Receiver ESP32 빌드 | 사용자 로그상 2/2 통과 |
| Receiver 진단 PWM / 반복 | 101/101, 50/50 UART 보고값 |
| Matrix | 158/158 정상 상태 보고; 전체 광학 검증 미완료 |
| 음향 | 29종 3회 순차 소프트웨어 완료; 청음/계측 미확인 |
| CdS 조도 센서 | 추후 검증 |
| REAL CUBE | 최종 범위 제외 |
| 실제 회전 센서·LCD·MQTT 통합 | 미검증 |
| 능동형 햅틱 | 본 키트 범위 밖, 지도자 감독하 별도 검증 |

## 4. 통합 전 공유할 자료
기존 각도 읽기 코드의 입력/출력 부분, 센서 모델, 해상도, 단위, 유효성 판정, 타임스탬프, 회전 방향 및 실제 각도 로그 일부를 공유합니다. 독립 재생의 `status`, `clicks`, `motion`, `page`, `requested_virtual`, `applied_virtual`을 비교합니다. 가상 ACK는 실제 통신 ACK가 아닙니다. 실제 센서 코드 및 하드웨어 설정을 확인하지 않고 원본을 덮어쓰지 않습니다.

## 5. 동봉 자료
`include/`, `simulation/`, `tests/`, `samples/`: 기존 포팅 코드와 합성 시험. `docs/portfolio/`: Receiver 실물 검증 증거와 한계. `tools/hardware-validation/`: 별도 USB-only Receiver 진단 도구(오프라인 각도 시험에는 불필요). `TEST_RESULTS.txt`: 이번 오프라인 재실행 결과. 원본 Flash 백업과 임시 ESP32 펌웨어 바이너리는 포함하지 않습니다. WASM은 오프라인 재생용입니다.
