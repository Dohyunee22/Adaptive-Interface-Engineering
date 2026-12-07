> **개발 이력 / Historical document:** 이 문서는 이전 단계의 기록이다. 2026-12-07 최신 BLE 통합 상태는 [README.md](README.md)와 [실물 검증 보고](docs/release/2026-12-07/HARDWARE_VALIDATION.md)를 우선한다. 아래 원문은 보존한다.

# Accessible Dial — 최종 공유 소프트웨어 통합본

2026-12-07 / 기준: LCD Stability V2. 사용자가 V2 실물 LCD에서 화면 깨짐이 사라졌다고 보고했다. 별도의 사진, 빌드 로그, 전체 실물 검증 기록은 미제공. 기존 햅틱 구동 원본은 이 패키지에 없다.

## 통합 구성
- `firmware/HapticKnobAutoTune/`: 공유판 Sender, 기존 상태 머신, 입력, BLE/USB 및 V2 LCD. SPI 10 MHz, GC9A01A 1.1.1, GFX 1.11.11, BusIO 1.16.2. V2 펌웨어와 설정 바이트 동일.
- `receiver/`: 기존 Receiver_v5, BLE central, exact output, Node-RED. 원본과 동일.
- `accessible/`, `host/`, `lab/`, `preview/`: USB/웹/가상 시험 소스. 원본과 동일.
- `porting_kit/`: 기존 각도 포팅/회귀 시험. 원본과 동일.
- `RUN_INTEGRATION_TESTS.command`: 전체 오프라인 검증; V2에서 중복 실행된 버퍼 시험 한 번 제거.
- `FINAL_SOURCE_COMPARISON.tsv`: 원본 haptic25 대비 파일별 SHA-256 및 변경 상태 (신규 문서와 매니페스트 자체 제외).
- `FINAL_HOST_TEST_LOG.txt`: 최종 패키지 호스트 시험 로그. 마지막 Python 11개 시험까지 OK; 도구 시간 제한으로 전체 쉘 종료 코드와 최종 PASS 문구는 확보하지 못함.

## 실행 (Mac, 오프라인)
`bash RUN_INTEGRATION_TESTS.command`

## 검증 구분
- 이전 통합판: 사용자 Mac에서 전체 Host/SIL PASS 및 ESP32-S3 타깃 빌드 PASS (12.71초, RAM 19.7%, Flash 앱 영역 53.6%). V2 빌드 로그와 혼동하지 않는다.
- V2/최종: 260 버퍼 화면, 91 LCD 픽셀 비교, 75 게임 프레임, 16 페이지/89 메뉴, 1,000 양방향 입력, 20,000 가상 이벤트, Python 7+4+11 시험 로그 PASS. 실제 LCD 깨짐 해소는 사용자 관찰; 전체 화면 전환, 깜빡임, 장시간 운용, FPS, 실물 BLE/USB 통신 및 햅틱 통합은 미확인.
- 별도 Receiver 실물 진단: Matrix 15/15 및 음향 29종 육안/청음 PASS, RGB 육안 FAIL, 터치 변화 미확인, CdS 분포 중첩. 이 패키지의 실물 통합 시험 결과가 아님.

## 제한 및 인수인계
이것은 모든 제공된 공유판 소스와 검증 자료의 통합본이다. 실물 햅틱 구동 원본 및 최신 GitHub 작업 트리의 전체 소스는 제공되지 않아 병합하지 않았다. 기존 하드웨어 구동부 및 안전 제한은 변경하지 않았다. 실물 햅틱과 최종 LCD 결합은 담당자가 원본 소스와 비교해 수행해야 한다. 기존 실물 펌웨어, 사용자 인증정보, Flash 백업은 배포 파일에 포함하지 않는다. 조원 공유 소스 공개는 권리자 동의 필요. 이전 문서는 당시 버전의 이력이며, 최신 상태는 이 문서를 기준으로 한다.
