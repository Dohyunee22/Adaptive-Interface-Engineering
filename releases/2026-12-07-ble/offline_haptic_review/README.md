# Accessible Dial — 햅틱 이벤트 검토 및 인수인계

## 시작하기
기준 프로젝트: `AccessibleDial_Report_Aligned.zip`. 기존 펌웨어는 변경하지 않는다. 이 패키지는 **저장된 텍스트 로그를 오프라인 분류하는 C++11 모듈**이다. 실제 모터 구동, FOC, 보정, 출력 인터페이스, 안전 인터록은 포함하지 않는다. 태건님에게 기존 프로젝트 ZIP과 이 ZIP을 함께 전달하면 된다.

Mac/Linux에서 압축 해제 후 이 폴더에서 `bash run.sh`를 실행한다. 별도 Arduino 라이브러리, PlatformIO, MQTT, 하드웨어가 필요하지 않다. C++ 컴파일러가 필요하다. 기본 입력은 합성 예시이며 실제 실험 결과가 아니다. 저장해 둔 송신부 로그를 분석하려면 `bash run.sh /path/to/sender-log.txt`를 실행한다. 따로 결과를 저장하려면 새 파일명으로 `./build/feedback_review /path/to/sender-log.txt > review.txt`를 실행한다(셸의 리다이렉션은 기존 파일을 덮어쓸 수 있으므로 주의).

## 파일 역할
- `include/feedback_event.h`: 이벤트 이름과 분류/의미 테이블, 엄격한 텍스트 파서.
- `src/main.cpp`: 저장 로그 분석 실행 파일, 발생 횟수 집계.
- `tests/test_feedback.cpp`: 39개 이벤트 매핑 및 잘못된 입력 테스트.
- `EVENT_CONTRACT.txt`: 기준 송신부 소스에서 확인한 리터럴 이벤트 이름 목록.
- `examples/demo_log.txt`: 합성 로그 예제.
- `TEST_RESULTS.txt`: 이 패키지의 실제 GCC/Clang 호스트 실행 로그.

## 기존 프로젝트에서 확인할 위치
| 파일 | 책임 |
|---|---|
| `Sender_v3/src/main.cpp` | `feedback()` 로그 출력, `rotate()` 상대 회전, `dispatch()` 명령 발행, `onMessage()` 적용 응답 검증, `serviceSensor()` 센서 진단 |
| `Sender_v3/include/dial_logic.h` | 밝기 범위 및 논리적 프로파일 |
| `Sender_v3/include/interface_state.h` | 표시 상태 및 선택형 조도 추천 |
| `Sender_v3/include/report_hardware.h` | 보고서 기준 센서/LCD 사양 |
| `Receiver_v5/src/main.cpp` | 조명 PWM 적용 및 상태 반환 |
| `DESIGN_BASIS.md`, `REQUIREMENTS.md`, `TEST_PLAN.md` | 설계 선택, 범위, 시험 계획 |

## 이벤트 해석상의 제약
- `VALUE_CHANGED`: 회전 경로의 요청 변경. 직접 숫자 입력 및 모든 실제 단계 변경을 대표하지 않는다. 여러 단계의 이동이 한 이벤트에 포함될 수 있다.
- `ENDPOINT`: 논리적 한계 안내이지 물리적 회전 정지가 아니다.
- `ACK_APPLIED`: 수신부의 PWM 적용 보고. 실제 광량이나 촉각 확인이 아니다.
- `SIM_APPLIED`: 모의 적용. 실물 검증으로 집계하지 않는다.
- `SYNCED`: 통신 상태 재조회 성공. 전체 장비가 정상이라는 뜻이 아니다.
- `SENSOR_READY`: 센서의 정상 판독 보고. 전체 시스템 복구를 뜻하지 않는다.
- 이벤트는 로그 문자열이며 타임스탬프, 순번, 각도, 모든 상태 전이가 들어 있지 않다. 이벤트 개수로 성공률을 계산하거나 물리 구동 허용 여부를 판단해서는 안 된다. 알 수 없는 이벤트는 unknown으로 표시한다.

## 인수인계 확인 사항
현재 보고서의 AS5600/ESP32-S3/GC9A01 및 별도 ESP32 수신부 구성과 1/10/25% 논리 프로파일은 유지한다. 초기 계획서의 MT6701/DRV8313 구성과 혼동하지 않는다. 사용자가 제공한 빌드 로그에서는 기존 프로젝트 5개 환경이 모두 성공했지만, 이는 실물 동작 검증이 아니다. 이 패키지는 별도의 PC용 도구로만 검증했다.

능동형 햅틱은 실험 담당자가 정확한 실물 부품의 모델, 정격, 기구 및 보호 설계와 안전 검증 계획을 확인한 뒤 별도로 맡아야 하는 범위다. 현재 코드와 이 검토 도구는 구동 명령을 제공하지 않으며, 사람에게 전달되는 힘을 시험한 결과도 없다. 기존 컴파일 성공본을 보존하고, 담당자는 독립적인 검토 결과를 남긴 후 통합 여부를 결정한다.

## 확장판: PC용 가상 다이얼 검증
기존 이벤트 분석은 그대로 유지했다. 이번에는 조작 입력과 표시 상태를 단계별로 검토하는 독립 실행 프로그램을 추가했다. `include/reference/dial_logic.h`는 Report_Aligned의 송신부에서 복사한 동일 파일이다. 이 복사본은 시험 전용이며 펌웨어 원본을 대체하지 않는다.

| 추가 파일 | 역할 |
|---|---|
| `include/reference/dial_logic.h` | 원본과 동일한 논리적 각도·밝기 알고리즘 |
| `include/virtual_dial.h` | 모의 요청값·적용값·프로파일·장애 상태 |
| `src/preview.cpp` | 텍스트 시나리오를 읽어 CSV 상태 이력 생성 |
| `examples/virtual_scenario.txt` | 정상 조작, 역회전, 논리 한계, 연결 및 센서 장애 예시 |
| `tests/test_virtual_dial.cpp` | 경계조건, 모의 복구, 프로파일 및 난수 상태 검증 |
| `tests/test_preview_cli.py` | CSV 출력과 잘못된 입력 처리 검사 (Python 3) |
| `tools/compare_source.py` | 원본 메인 소스와 참조 헤더 및 이벤트 목록 비교 |

### 실행 순서 (Mac/Linux)
```bash
bash run.sh
# 기존 송신부 로그만 분석
./build/feedback_review /path/to/sender-log.txt
# 합성 시나리오만 실행하여 CSV 기록
./build/dial_preview examples/virtual_scenario.txt > preview.csv
# 메인 프로젝트 원본과 대조 (선택; 경로를 실제 위치에 맞춤)
python3 tools/compare_source.py "$HOME/Desktop/AccessibleDial"
```
Python 3가 없으면 추가 CLI 시험은 건너뛰며 C++ 시험은 그대로 실행한다. `preview.csv`는 합성 데이터다. 기존 로그 분석은 원래 `EVENT` 형식에만 대응한다. 가상 시험의 `PREVIEW_` 라벨은 기존 펌웨어 이벤트가 아니며 MQTT나 장치에 전송되지 않는다.

### 합성 시나리오 명령 (PC 프로그램에서만 사용)
`profile 1|10|25`: 논리 프로파일 변경; `rotate 정수`: 가상 단계 이동; `angle 실수`: 가상 각도 표본(0 이상 360 미만); `apply`: 모의 적용; `link 0|1`: 가상 연결 상태; `sensor 0|1`: 가상 센서 상태; `sync 0~100`: 합성 적용값 재동기화; `status`: 상태 출력. 한 줄에 명령 하나. `#`로 시작하는 줄은 주석이다. 문법 오류는 해당 줄을 무시하고 비정상 종료 코드로 알린다. 합성 적용값 -1은 동기화되지 않았다는 뜻이다.

### 인수인계 및 검증 범위
가상 상태 모델은 편의를 위해 확인 응답을 명시적으로 입력받도록 단순화했다. 실제 MQTT의 순번, 세션, 타임아웃, 큐, 비동기 타이밍, 센서 진단을 재현하거나 검증하지 않는다. 기존 펌웨어와 일치하는 것은 복사된 각도·밝기 알고리즘과 리터럴 이벤트 이름이다. 가상 센서/연결 플래그는 교육용 상태이며 물리 장비의 안전 인터록이 아니다. 기존 펌웨어를 그대로 유지하고 PC 결과와 실제 시험 결과를 구분한다. 이 패키지에는 모터 구동, FOC, 전류·토크 출력, 물리적 클릭감, 모터 연결 또는 보정 절차가 없다. 실제 능동형 햅틱 및 안전 검증은 실험 담당자의 별도 책임 범위다.
