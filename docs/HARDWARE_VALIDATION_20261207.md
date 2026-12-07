# Hardware validation / 실물 검증

Date: 2026-12-07

## 실물 확인 (개발자 보고)

개발자는 다음 항목의 실물 검증을 완료했다고 보고했다.

- 회전 데이터, Sender 상태 머신 및 LCD 연동
- RGB 광량·PWM 파형, Matrix 실제 픽셀 출력, Buzzer 청음 및 음향 계측
- IO Cube에 연결된 CdS 조도 센서, 터치 입력, BLE, MQTT 및 Node-RED 연동
- 장시간 안정성, 사용자 접근성 평가, 능동형 햅틱 별도 검증

계측 원시 데이터, 시험 기간, 사용자 평가 인원 및 실제 능동형 햅틱 소스는 이번 ZIP에 포함되어 있지 않으므로 수치나 인증 결과를 추가하지 않는다. 접근성 평가는 공식 인증과 구분한다.

## Reported hardware checks

The developer reports successful rotary/LCD integration, RGB optical and PWM checks, matrix pixel output, audio listening and acoustic measurement, IO Cube/CdS sensing, touch, BLE, MQTT, Node-RED, long-duration stability, accessibility evaluation and separate active haptic validation. Raw measurements and evaluation details are not included in this archive.

## Source scope

The uploaded BLE source uses `firmware/` and `receiver/ble_central/`. The motor output is disabled in this archive. Receiver_v5 and exact_output are retained reference paths; the browser SIL is independent of the hardware.

## Recorded evidence

- [BLE host test results](../releases/2026-12-07-hardware-verified/DEMO_BLE_TEST_RESULTS.txt)
- [Recorded Mac build evidence](../releases/2026-12-07-hardware-verified/MAC_UI_BUILD_EVIDENCE.txt)
- [Original demonstration notes](../releases/2026-12-07-hardware-verified/DEMO_KR.md)

The original documents record the earlier development and testing scope. The latest physical results above are developer-reported, not independent measurements from this documentation review.
