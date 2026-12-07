> **개발 이력 / Historical document:** 이 문서는 이전 단계의 기록이다. 2026-12-07 최신 BLE 통합 상태는 [README.md](README.md)와 [실물 검증 보고](docs/release/2026-12-07/HARDWARE_VALIDATION.md)를 우선한다. 아래 원문은 보존한다.

# 2026-12-07 시연 수정본 안내

최신 시연 절차 및 변경 사항은 `DEMO_KR.md`를 먼저 읽는다. 기존 안내는 아래에 개발 이력으로 보존한다.

# Accessible Dial — 조원 전달용 통합본 (2026-12-07)

## 먼저 읽을 파일
- `TEAM_HANDOVER_KR.md`: 원본 공유판 대비 변경 목록 및 담당자 확인 항목.
- `RELEASE_KR.md`: 최신 통합 기준과 시험 범위. 이전 README 및 로그는 개발 이력이다.
- `MAC_UI_BUILD_EVIDENCE.txt`: 사용자 제공 ESP32-S3 빌드 근거.

## 적용 기준
사용자가 실물에서 정상 작동을 확인한 Original UI Port의 펌웨어 및 Receiver 소스는 수정하지 않았다. 원본 UI 16페이지/89메뉴, 회전·정지 UX, LCD SPI 10MHz 및 RGB565 스트립 출력 유지. 정상 LCD 펌웨어 재업로드 불필요.

## 검증 (PC 전용)
압축을 해제하고 내부 `AccessibleDial_Integrated_Original_UI` 폴더에서 실행한다.

```bash
shasum -a 256 -c RELEASE_SHA256.txt
bash RUN_RELEASE_CHECKS.command
```

## 제한
haptic25 공유판에는 실제 모터 구동부/FOC가 포함되어 있지 않다. 실제 모터 구동 및 물리적 경계 저항은 미통합·미검증 상태이며, 오프라인 이벤트 검토 도구는 구동 코드가 아니다. 현재 장치의 정상 작동 펌웨어를 보존하고 실물 구동부의 통합 및 안전 검증은 실험 담당자가 수행한다. 실제 전체 시스템 통합 시험 및 재업로드는 이번 패키징에서 수행하지 않았다. 기존 권리와 라이선스를 유지하며 외부 공개 전 조원 동의 필요. Flash 백업은 포함하지 않았다.

## 이번 패키징
기존 통합본의 모든 소스 및 자료를 바이트 단위로 보존하고 이 안내문과 인수인계 문서만 추가했다. 기존 매니페스트는 신규 문서를 포함하도록 재생성했다. 인수인계 문서의 ZIP 해시는 이전 기준 통합본의 해시다.
