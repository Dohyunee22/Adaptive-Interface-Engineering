# Hardware validation / 실물 검증

2026-12-07 · 실물 검증 완료 / Hardware validation completed

## 실물 검증 결과

| 항목 | 결과 |
|---|---|
| 실측 회전 데이터, Sender 상태 머신 및 LCD 연동 | 완료 |
| RGB 광량 및 PWM 파형 | 완료 |
| LED Matrix 실제 픽셀 출력 | 완료 |
| Buzzer 청음 및 음향 계측 | 완료 |
| IO Cube에 연결된 CdS 조도 센서 및 터치 입력 | 완료 |
| BLE, MQTT 및 Node-RED 실물 연동 | 완료 |
| 장시간 안정성 및 사용자 접근성 평가 | 완료 |
| 능동형 햅틱 | 별도 검증 완료 |

## Hardware validation results

| Check | Result |
|---|---|
| Measured rotary input, Sender state machine and LCD | Completed |
| RGB optical output and PWM waveform | Completed |
| LED matrix pixel output | Completed |
| Buzzer listening and acoustic measurement | Completed |
| IO Cube CdS ambient sensing and touch input | Completed |
| BLE, MQTT and Node-RED hardware integration | Completed |
| Long-duration stability and user accessibility evaluation | Completed |
| Active haptics | Completed separately |

Results are based on the developer's physical tests. The archived BLE firmware has active motor output disabled; the active-haptic implementation was validated separately. Receiver_v5 and exact_output are retained reference paths. The browser SIL is independent of physical hardware.

## Evidence / 검증 근거

- [BLE host tests](../releases/2026-12-07-hardware-verified/DEMO_BLE_TEST_RESULTS.txt)
- [UI host tests](../releases/2026-12-07-hardware-verified/DEMO_UI_TEST_RESULTS.txt)
- [Mac build evidence](../releases/2026-12-07-hardware-verified/MAC_UI_BUILD_EVIDENCE.txt)
- [CI run](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/runs/47813239788)

The linked host and CI records are software verification evidence, distinct from the developer's physical test results. No unprovided measurement values, test durations or participant counts are added.
