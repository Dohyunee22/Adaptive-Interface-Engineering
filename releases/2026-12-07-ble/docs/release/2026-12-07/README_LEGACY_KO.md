> **개발 이력 / Historical document:** 이 문서는 이전 단계의 기록이다. 2026-12-07 최신 BLE 통합 상태는 [README.md](README.md)와 [실물 검증 보고](docs/release/2026-12-07/HARDWARE_VALIDATION.md)를 우선한다. 아래 원문은 보존한다.

# HAPTIC ONE — TEAM SHARE

조원 간 기능 통합 및 인터페이스 확인을 위한 소스 패키지이다. 2026-12-05 USB/BLE 통합판을 바탕으로 작성하였다. 원본 펌웨어와는 다른 공유판이다.

## 구성

| 위치 | 내용 |
|---|---|
| `firmware/HapticKnobAutoTune/` | ESP32-S3 송신부, 원형 LCD, 입력 처리, USB/BLE, 공유용 모터 인터페이스 |
| `receiver/` | 케플러 수신기, BLE 중앙 장치, 출력 연동, Node-RED 흐름 |
| `accessible/`, `host/` | USB 조작 화면 및 PC 연동 |
| `lab/`, `preview/` | 가상 다이얼, LCD, 조명, 타이머, 음향, 게임 및 수신기 연동 |
| `porting_kit/`, `tools/`, `tests/` | 포팅 도구, 앱 빌드 보조 도구, 검증 코드 |

## 실행

PC에서 `python3 tools/open_studio.py lab`을 실행하고 표시된 로컬 주소를 Chrome 또는 Edge에서 연다. `START_BLE_MAC.command` 또는 `START_BLE_WINDOWS.cmd`도 사용할 수 있다. 미리보기는 `python3 tools/open_studio.py preview`, USB 화면은 `python3 tools/open_studio.py accessible`로 실행한다. Python 브리지 의존성은 `python3 -m pip install -r host/requirements.txt`로 설치한다.

송신부는 Arduino IDE에서 `firmware/HapticKnobAutoTune/HapticKnobAutoTune.ino`를 열거나 `cd firmware` 후 `pio run`으로 빌드한다. ESP32-S3 및 GC9A01A 라이브러리가 필요하다. 수신기별 `platformio.ini`는 해당 디렉터리에서 사용한다. 실제 보드 업로드 및 결선은 담당자가 보드와 핀 배치를 확인한 뒤 수행한다.

## 제어 원리 요약

각도 센서의 값을 읽고 모드와 기준 각도를 기준으로 복원력 또는 클릭감을 계산하는 구조이다. 스프링은 일반적인 위치 비례 복원력, 클릭감은 일정 각도 간격의 주기 함수로 개략화하였다. 출력은 정규화된 값이며 실제 토크나 전압이 아니다. 모터의 실제 구동, FOC 구현, 자동 보정, 안정화 및 개인 최적화 계수는 포함하지 않았다. 공유용 펌웨어의 모터 ENABLE 및 PWM 핀은 LOW 상태를 유지하며 START/ARM/CAL/TUNE 등은 거부한다. 실제 모터 전원은 분리한 상태에서 통합 시험한다.

공유판의 각도 입력은 기준 원본의 AS5600 I2C 설정을 따른다. MT6701 등 다른 센서 및 실제 보드 배치는 별도 확인이 필요하다. 원본의 실물 햅틱 효과와 동일하지 않으며 앱 설정의 영구 저장, 구동 모드별 정밀 파형, 모터 캘리브레이션은 지원하지 않는다. 웹 햅틱 모델도 단순 참고 모델이다.

## 검증

`bash RUN_TESTS.command`는 PC의 C++17 컴파일러와 Node.js를 사용하는 시험이다. 원본의 모터 시험은 제외하였다. `TEST_RESULTS.txt`는 이 공유판에서 수행한 검증 결과이다. 실제 ESP32-S3 빌드·업로드·모터 시험은 수행하지 않았다.

조원 통합용으로 제공한다. 별도 합의 없이 원본 제어부 또는 프로젝트 전체에 대한 권리 이전을 의미하지 않는다. 제3자 코드의 기존 라이선스는 그대로 적용된다.
