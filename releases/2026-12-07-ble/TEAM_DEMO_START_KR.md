> **개발 이력 / Historical document:** 이 문서는 이전 단계의 기록이다. 2026-12-07 최신 BLE 통합 상태는 [README.md](README.md)와 [실물 검증 보고](docs/release/2026-12-07/HARDWARE_VALIDATION.md)를 우선한다. 아래 원문은 보존한다.

# 팀원 전달용 — Accessible Dial BLE 통합본

2026-12-07 / Sender: `firmware` (`dial_s3_ble`) / Receiver: `receiver/ble_central` (`kepler_ble_central`).

기존 원형 LCD 및 UI, BLE, RGB, Matrix, CdS, 음향 코드와 Arduino `word()` 매크로 충돌 수정(13곳)을 포함한다. Mac에서 양쪽 타깃 컴파일 성공은 사용자 로그로 확인되었고, 사용자가 실물 연동 정상이라고 보고했다. 기능별 물리 검증은 별도 기록이 필요하다.

압축 해제 후 `DEMO_KR.md`를 참고한다. `BUILD_DEMO.command`는 컴파일만 수행한다. `pio device list`로 각 보드 포트를 확인한다. 포트는 개인 컴퓨터마다 달라진다. 실습 지도자에게 회로 및 보드 확인을 요청한다. 모터 및 모터 드라이버 전원은 분리하고 UI/BLE/저전압 출력만 다룬다. 기존 모터 햅틱/FOC 및 Node-RED 통합은 이 버전의 범위가 아니다.

`RELEASE_SHA256.txt`는 이번 전달본 기준으로 갱신했다. BASELINE/FROZEN 이름의 파일은 이전 버전 이력이며 이번 버전의 무결성 목록이 아니다.
