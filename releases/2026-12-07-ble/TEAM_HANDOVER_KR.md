> **개발 이력 / Historical document:** 이 문서는 이전 단계의 기록이다. 2026-12-07 최신 BLE 통합 상태는 [README.md](README.md)와 [실물 검증 보고](docs/release/2026-12-07/HARDWARE_VALIDATION.md)를 우선한다. 아래 원문은 보존한다.

# Accessible Dial — 최종 통합 인수인계 (2026-12-07)

## 적용 기준
- 배포 파일: AccessibleDial_Integrated_Original_UI.zip
- 정상 작동 보고 기준: AccessibleDial_Original_UI_Port.zip
- 조원 공유판: haptic25(1).zip (README_KO.md에 실제 구동부 미포함 명시)
- 원본 UI 16페이지/89메뉴, 회전·정지 UX, SPI 10MHz와 RGB565 스트립 전송을 유지한다.

## 이번 비교 결과
- ZIP 무결성 검사: PASS
- 배포 파일 내부 SHA-256 목록: 396/396 일치
- 정상 작동 UI 포팅판 대비 firmware/: 47/47, receiver/: 50/50 일치 (추가·삭제 없음)
- 조원 공유판 대비 HapticEngine.h, MotorController.hpp: 변경 없음. 실제 모터 구동 비활성 상태 유지.
- 실제 모터 구동 원본 미제공. 이번 작업에서 하드웨어 재업로드 또는 모터 실물 시험을 수행하지 않았다.
- 기준 통합본 ZIP SHA-256 (이번 전달용 ZIP과 구분): daad9dcfb927b0b472cee4dff3084f9a966e4209af2760d1df93db3a362dd775

## 조원 공유판 대비 펌웨어 변경 목록 (검토용, 자동 병합 지시 아님)
- `firmware/HapticKnobAutoTune/AccessibleApp.cpp` — 변경
- `firmware/HapticKnobAutoTune/AccessiblePanel.h` — 변경
- `firmware/HapticKnobAutoTune/AccessibleRuntime.hpp` — 변경
- `firmware/HapticKnobAutoTune/AccessibleView.h` — 변경
- `firmware/HapticKnobAutoTune/BufferedLCDPanel.h` — 추가
- `firmware/HapticKnobAutoTune/RoundLCD.h` — 변경
- `firmware/HapticKnobAutoTune/src/accessible_kit/VirtualServices.hpp` — 변경
- `firmware/HapticKnobAutoTune/src/accessible_kit/adaptive_session.h` — 변경
- `firmware/HapticKnobAutoTune/src/accessible_kit/angle_input.h` — 변경
- `firmware/HapticKnobAutoTune/src/accessible_kit/angle_port.h` — 변경
- `firmware/HapticKnobAutoTune/src/accessible_kit/audio_feedback.h` — 변경
- `firmware/HapticKnobAutoTune/src/accessible_kit/block_game.h` — 변경
- `firmware/HapticKnobAutoTune/src/accessible_kit/context_services.h` — 변경
- `firmware/HapticKnobAutoTune/src/accessible_kit/dial_logic.h` — 변경
- `firmware/HapticKnobAutoTune/src/accessible_kit/matrix_extended.h` — 변경
- `firmware/HapticKnobAutoTune/src/accessible_kit/matrix_frame.h` — 변경
- `firmware/HapticKnobAutoTune/src/accessible_kit/report_hardware.h` — 변경
- `firmware/HapticKnobAutoTune/src/accessible_kit/rotary_ui.h` — 변경
- `firmware/HapticKnobAutoTune/src/accessible_kit/rotary_wire.h` — 변경
- `firmware/HapticKnobAutoTune/src/accessible_kit/sonic_audio.h` — 변경
- `firmware/HapticKnobAutoTune/src/accessible_kit/studio_services.h` — 변경
- `firmware/HapticKnobAutoTune/src/accessible_kit/time_session.h` — 변경
- `firmware/HapticKnobAutoTune/src/accessible_kit/white_ui_core.h` — 변경
- `firmware/HapticKnobAutoTune/src/accessible_kit/white_ui_view.h` — 변경
- `firmware/platformio.ini` — 변경

## PC 검증
```bash
shasum -a 256 -c RELEASE_SHA256.txt
bash RUN_RELEASE_CHECKS.command
```

## 최종 확인 항목
- [ ] 정상 작동한 LCD/UI 버전 유지 여부
- [ ] 원본 회전·정지 조작 및 0~100% 논리적 범위 제한
- [ ] Receiver 실제 출력 및 통신 확인 (별도 실험 환경)
- [ ] 실제 구동 원본 확보와 권한 확인 — 조원/실험 담당자
- [ ] 실제 촉각, 물리적 경계, 오류 시 안전 상태 검증 — 실험 담당자

논리적 경계 검증과 물리적 회전 제한은 구분한다. 이 공유판을 실제 햅틱 구동 원본의 대체물로 사용하지 않는다. 정상 작동하는 LCD 펌웨어는 다시 올릴 필요가 없다. 원본 Flash 백업은 개인 보관하며 공개 저장소에 포함하지 않는다.
