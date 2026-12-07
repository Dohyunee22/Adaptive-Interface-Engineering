> **개발 이력 / Historical document:** 이 문서는 이전 단계의 기록이다. 2026-12-07 최신 BLE 통합 상태는 [README.md](README.md)와 [실물 검증 보고](docs/release/2026-12-07/HARDWARE_VALIDATION.md)를 우선한다. 아래 원문은 보존한다.

# Accessible Dial — Sender / Receiver 실물 시연용 수정본 (2026-12-07)

## 기준 및 변경
원본 팀 인수인계 ZIP에서 기존 UI 16페이지/89메뉴, LCD 렌더러, 회전·정지 조작을 유지했다. BLE 시연은 `firmware` + `receiver/ble_central` 조합이다. Receiver_v5 및 exact_output은 과거 별도 경로이며 이번 BLE 경로로 교체하지 않는다.
- Sender: MUSIC1 기능 복원. 활성 Receiver 세션, 정상 센서, 오디오 사용 가능/허용, Quiet 해제, 타이머·게임 잠금 해제 시에만 시작한다. 연결 또는 해당 조건 상실 시 종료한다. 별도 USB 시험 음악에서만 임시 MUSIC TEST LCD를 표시하며 회전으로 음량을 조절한다. 기존 Secret Melody/Sound Sculpture 메뉴를 유지한다. 시험 음악은 원형 메뉴에 추가하지 않았으며 USB에서 종료해야 한다.
- Receiver: 기본 빌드에서 CdS 사용. 연결되지 않은 경우 `kepler_ble_no_cds` 환경 사용. 기존 GPIO36(ADC)과 RGB GPIO12/13/14, I2C21/22 설정 유지. 센서의 실제 출력 범위와 보드 커넥터 매핑은 담당자의 확인이 필요하다.
- RGB: 기존 active-high PWM 기본값 유지, 실제 회로의 극성이 반대인 것으로 확인된 경우에만 `kepler_ble_active_low` 환경을 선택한다. 논리 밝기, PWM readback 및 ACK 일치 검사 유지. PWM readback은 실제 광출력 측정이 아니다.
- Matrix: `MXSHIFT -2` ~ `MXSHIFT 2`로 9열 순환 보정. 기본값 0, 실제 오른쪽 밀림을 확인한 경우 -1 또는 -2를 시험한다. 72픽셀을 보존하며 가장자리 픽셀이 반대편으로 순환한다. 다음 프레임 갱신(정상 연결에서 약 1초 이내 목표)에 반영되며 재부팅 시 0으로 복원된다. 실제 기판의 좌표 오류 원인은 아직 확정되지 않았다.
- Receiver 진단: `STATUS`, `DIAG`, `ADC`, `MXSHIFT 0` 등. ADC 값이 실제 환경 변화와 함께 움직이는지 확인해야 한다.

## 검증 및 컴파일 (Mac)
압축 해제 후 내부 `AccessibleDial_Integrated_Original_UI` 디렉터리에서 실행:
```bash
export PATH="$HOME/.platformio/penv/bin:$PATH"
shasum -a 256 -c RELEASE_SHA256.txt
bash RUN_RELEASE_CHECKS.command
bash BUILD_DEMO.command
pio device list
```
BUILD_DEMO는 타깃 컴파일만 수행하며 업로드하지 않는다. PlatformIO가 필요하다. 두 보드는 담당자가 정확한 포트를 확인한 뒤 해당 프로젝트의 업로드를 별도로 수행한다. 모터/FOC는 이 패키지에서 통합하지 않았으며 모터 전원을 분리한 상태로 저전압 UI 및 출력 시연만 진행한다.

## 시연 순서
1. Sender와 Receiver의 정확한 펌웨어 및 보드 식별. USB 시리얼 모니터는 115200 baud, 줄 종료 LF.
2. Sender `APP CAPS`, `APP ROUTE`, `APP STATUS`, `APP LASTACK`; Receiver `STATUS`, `DIAG`, `ADC` 확인. 정상 연결은 `APPROUTE,BLE_KEPLER` 및 Receiver `CONNECTED`.
3. Sender 다이얼로 Light 밝기 변경, 0/25/50/75/100%에서 Receiver 실제 RGB 점등·밝기와 PWM 확인. active-high 기대 PWM 0/64/128/191/255(일부 LEDC 100% readback은 256).
4. Matrix 화면과 실물 비교. 밀림이 보이면 Receiver `MXSHIFT -1` 또는 `MXSHIFT -2`를 각각 시험하고 정상 위치를 기록한다. 기본으로 복원하려면 `MXSHIFT 0`.
5. Receiver `ADC` 값을 확인하고 조도 변화 전후를 비교한다. Sender `APP STATUS`의 APPCTX 조도 정보도 확인한다. 조도 입력이 없으면 no_cds 환경 사용.
6. 원본 메뉴 Secret Melody 및 Sound Sculpture를 시험한다. 별도 음악 시험은 Sender `APP MUSICPLAY 0`, `APP MUSICVOL 50`, `APP MUSICCLICK` (일시정지/재개), `APP MUSICSTOP` (종료). 시험 음악 중 회전은 음량만 변경한다.
7. Receiver의 `PAUSE`/`RESUME`으로 연결 끊김 및 재연결을 점검한다. 실제 LED·Matrix·부저·CdS·LCD 동작은 시연자가 직접 관찰한다.

## 이번 검증 범위
- `DEMO_BLE_TEST_RESULTS.txt`: 호스트 BLE 통합 테스트 9/9 PASS. 실제 Sender 및 Receiver C++와 GATT/하드웨어 대역 사용.
- `DEMO_UI_TEST_RESULTS.txt`: 원본 UI 호스트/SIL 전체 스크립트 PASS. 193개 원본 렌더러 프레임, 260개 RGB565 버퍼 프레임 및 20,000개 가상 입력 이벤트 검증.
- 실제 ESP32 타깃 빌드/업로드, 실제 하드웨어, 광출력/음압/실측 ADC, Matrix 좌표 보정 선택은 미검증. 모터/FOC 미포함. 기존 웹 시뮬레이터 소스는 이번 BLE 수정에서 변경하지 않았다.
- 기존 README/로그/매니페스트 및 비교 자료는 원본 개발 이력이며, 이번 변경의 기준은 DEMO_KR.md와 DEMO_*_TEST_RESULTS.txt이다. 원본 배포 매니페스트는 BASELINE_HANDOVER_*에 별도 보존했다. 현재 파일의 무결성 기준은 RELEASE_SHA256.txt이다.


## 2026-12-07 팀 전달용 수정
Arduino `word(...)` 매크로 충돌 방지를 위해 프로토콜 파서의 `word` 식별자 13곳을 `nextToken`으로 변경했다. 사용자 Mac 로그에서 Sender 및 수정 후 Receiver 타깃 컴파일 성공을 확인했다. 사용자는 양쪽 통합 동작이 잘 된다고 보고했으며, 개별 실물 기능별 시험 결과는 별도로 기록되지 않았다. USB 포트는 컴퓨터마다 다르므로 기존 포트명을 그대로 사용하지 않는다. 모터/FOC는 제외한다.
