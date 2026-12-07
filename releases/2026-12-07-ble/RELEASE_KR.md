> **개발 이력 / Historical document:** 이 문서는 이전 단계의 기록이다. 2026-12-07 최신 BLE 통합 상태는 [README.md](README.md)와 [실물 검증 보고](docs/release/2026-12-07/HARDWARE_VALIDATION.md)를 우선한다. 아래 원문은 보존한다.

# Accessible Dial — 원본 UI 통합판 (2026-12-07)

## 확정 기준
- 사용자가 실물에서 정상 작동했다고 보고한 `AccessibleDial_Original_UI_Port.zip`의 firmware/ 및 receiver/를 그대로 유지한다. LCD SPI 10MHz, RGB565 스트립 전송, 원본 16페이지/89메뉴, 회전·정지 UX 고정. 재업로드 불필요.
- 원본 포팅 키트 V2와 Receiver 소스, 원본 가상 웹 실험실, 기존 비교용 자료를 함께 보존한다. 원본 웹은 오프라인 SIL이며 실물과 연결되지 않는다. 이전 클릭 기반 웹은 비교 자료다.
- `offline_haptic_review/`는 제공된 All_GitHub(2).zip 내 `archive/AccessibleDial_Haptic_Review-2.zip`에서 복원한 PC 전용 검토 도구다. 펌웨어와 별개이며 장치에 전송하지 않는다.

## 햅틱 요구사항과 검증 범위
| UX 요구 | 수용 기준 |
|---|---|
| 자연스러운 회전 | 기존 회전/정지 방식과 메뉴 순서 유지; 논리 이벤트와 화면 일치 |
| 단계 변화 | 원본 밝기 1/10/25% 프로파일 보존; 요청과 실제 적용 보고 구분 |
| 0%/100% 경계 | 값이 범위 밖으로 나가지 않으며 반대 방향 조작 시 정상 복귀; 기존 ENDPOINT는 논리적 안내 이벤트 |
| 메뉴/선택/확인/장애 | 원본 이벤트 의미 구분; 클릭이나 새 LCD 메뉴를 추가하지 않음 |
| 실제 촉각과 물리적 회전 제한 | 요구사항으로만 기록. 원본 실제 구동부 미제공; 힘/진동/제동 구현이나 검증은 포함하지 않음. 실험 담당자가 사람과 장비에 대한 안전을 검토해 별도 판단 |

실물에서 강하게 회전을 저지하는 기능은 고토크 구동부에서 손 부상 위험이 있으므로 이 패키지에서 활성화하거나 제어값을 제시하지 않는다. 논리적 0~100% 제한과 실제 기계적 정지는 서로 다른 기능이다. 원본 공유판의 모터 비활성 상태 그대로 유지. 실제 모터 토크 및 진동이 정상이라고 보고하지 않는다.

## 검증 및 실행 (PC 전용)
```
shasum -a 256 -c RELEASE_SHA256.txt
bash RUN_RELEASE_CHECKS.command
```
- 기존 Original UI 호스트 시험 종료 코드 0, 원본 웹 코어 5개 시험 로그, 이전 Mac 타깃 컴파일 및 사용자 LCD 확인 기록 보존. 이번 통합에서는 펌웨어를 변경하지 않았으며 타깃 재컴파일이나 실물 재검증은 실시하지 않았다.
- 이전 햅틱 이벤트 분류 39종, 가상 경계/방향/프로파일 606건, 합성 상태 전이 10,000건, CLI 잘못된 입력 7건: 오프라인 재실행 통과. 실제 구동 시험이 아님.
- `RELEASE_COMPARISON.tsv` 이전 통합판과 원본 UI 포팅판 비교, `FROZEN_FIRMWARE_SHA256.txt` 고정 소스, `MAC_UI_BUILD_EVIDENCE.txt` 사용자 제공 빌드 로그, `ORIGINAL_UI_RELEASE_TEST_LOG.txt` 및 `OFFLINE_HAPTIC_REVIEW_TEST_LOG.txt` 이번 PC 시험 로그.
- 원본 보드 전체 Flash 백업은 사용자 Mac에만 보존하며 포함하지 않음. 기존 제3자 라이선스 및 조원의 권리를 유지; 공개 배포 전 동의 필요.

## 원본 웹 SIL
```
bash START_ORIGINAL_WEB.command
```
브라우저에서 http://127.0.0.1:8000/ 열기. 기존 클릭 UI는 실물용 기준이 아니다.
