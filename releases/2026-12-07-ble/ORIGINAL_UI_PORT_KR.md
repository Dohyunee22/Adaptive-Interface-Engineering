> **개발 이력 / Historical document:** 이 문서는 이전 단계의 기록이다. 2026-12-07 최신 BLE 통합 상태는 [README.md](README.md)와 [실물 검증 보고](docs/release/2026-12-07/HARDWARE_VALIDATION.md)를 우선한다. 아래 원문은 보존한다.

# Accessible Dial — Original UI Port

## 기준과 범위
- 사용자 제공 `AccessibleDial_Angle_Input_Porting_Kit_V2(1).zip`의 19개 일치 헤더를 바이트 그대로 복원했습니다. 원본 LCD 렌더러는 제공된 `Adaptive-Interface-Engineering-sil-v1.1.0.tar`의 Sender_v3 `white_ui_render.h`에서 가져와 복사형 LCD Snapshot 인터페이스에 연결했습니다. 독립 참조는 `tests/reference/white_ui_render_reference.h`에 보존했으며 이름 충돌을 피하는 namespace 변경만 적용했습니다.
- 16페이지 / 89메뉴, 회전·정지(dwell), 원본 Blocks, Guide 음향, 원본 테마 및 부팅 로고를 기준으로 합니다. 클릭 선택 및 클릭 모드, 별도 음악 화면, 별도 MOTOR 화면을 LCD 경로에서 사용하지 않습니다. USB/BLE의 관리·진단용 직접 페이지/액션 명령은 보존합니다. 조원 공유판의 실제 모터 구동부는 포함되지 않았으며 기존 구동 관련 소스는 변경하지 않았습니다.
- 기존 Receiver 소스와 통신 소스는 보존했습니다. 다만 버튼 기능 거부와 capability 변경으로 과거 클릭 UI/브라우저와는 호환성이 달라집니다. `lab`, `accessible`, `preview`, 이전 START 스크립트 및 BASELINE 테스트는 비교용 자료이며 현재 UI 검증의 기준이 아닙니다. 원본 웹 전체의 실시간 장치 연동은 검증하지 않았습니다. `index.html`은 클릭 기반 실험실로 자동 진입하지 않습니다.

## LCD 전송
- 실물에서 화면 깨짐이 해소됐다는 사용자 확인이 있는 V2의 SPI 10 MHz 및 RGB565 합성 방식을 유지합니다. 16×16 인접 변경 타일을 가로 방향으로 묶어 전송합니다. 전체 프레임은 225회 호출 대신 15회 호출(240×16)입니다. 픽셀 데이터 자체는 최대 115200 bytes로 동일합니다. SPI 10 MHz에서 전체 전송의 이론적 하한은 92.16 ms이며 실제 시간은 더 길 수 있습니다. 이 변경으로 화면 전환 속도 및 찢어짐이 실물에서 해결됐다고 확정할 수 없습니다. LCD의 스캔 특성과 프레임 전송은 별개입니다. 화면 끄기/켜기 또는 SPI 주파수 상향은 도입하지 않았습니다.
- 추가 픽셀 버퍼 15360 bytes(두 개 240×16 RGB565 스트립), 8MB 빌드 설정과 PSRAM 미사용 상태는 V2와 동일합니다.

## 검증
- `bash RUN_ORIGINAL_UI_TESTS.command` 호스트 전용. 16페이지 / 89메뉴와 원본 렌더러 193 프레임 비교, 실제 포팅 C++의 원본 WASM 합성 CSV 103행 일치, 버퍼 260프레임, 부팅/복구 모의 LCD task, 원본 키트의 회귀 시험을 통과했습니다. 실행 로그 `ORIGINAL_UI_TEST_RESULTS.txt` 참조. 개별 native 컴파일 및 BLE wire 테스트 추가 통과. 원본 키트 자체의 1000 양방향 및 20000 이벤트 시험은 실제 타깃 펌웨어 전체의 시험과 구별합니다.
- 기존 `RUN_TESTS.command`, `RUN_INTEGRATION_TESTS.command`는 새 검증 스크립트로 연결됩니다. 과거 클릭 시험은 `BASELINE_RUN_*`으로 보존하되 이번 버전 PASS로 주장하지 않습니다. 기존 전체 수신기/BLE 및 브라우저 end-to-end 재시험은 완료하지 않았습니다.
- PlatformIO 타깃 컴파일과 실물 LCD 출력은 이번 수정본에서 미검증입니다. 실제 구동부의 복원, 수정 또는 구동은 범위 밖이며 실험 담당자가 관리해야 합니다. 실물 검증은 모터·드라이버·외부전원이 분리된 LCD 전용 보드에서 담당자 확인하에 진행합니다. 이전 V2와 원본 백업을 보존하세요.

## 빌드(업로드하지 않음)
```
"$HOME/.platformio/penv/bin/pio" run -d firmware -e dial_s3_ble
```
