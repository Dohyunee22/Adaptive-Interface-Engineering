# Hardware Validation — 2026-12-07

## Hardware Validation

Hardware integration and validation were completed
on December 7, 2026, as reported by the developer.

- Rotary input, state machine and LCD integration
- RGB light output and PWM waveform measurement
- LED matrix pixel output
- Buzzer playback and acoustic measurement
- CdS ambient light sensing and touch input
- BLE, MQTT and Node-RED communication
- Long-duration stability and accessibility evaluation
- Separate active haptic validation

Ambient light is measured using a CdS sensor
connected to the IO Cube.

The BLE release snapshot has active motor output
disabled. Active haptic validation was performed
separately.

Earlier BLE host tests recorded 9/9 passing results.


## 검증 기록

## 실물 검증

2026년 12월 7일 개발자가 송신부와 수신부의
통합 구현 및 실물 검증을 완료했다.

- 회전 입력, 상태 머신 및 LCD 연동
- RGB 광량 및 PWM 파형 측정
- LED Matrix 픽셀 출력
- Buzzer 청음 및 음향 계측
- CdS 조도 센서 및 터치 입력
- BLE, MQTT 및 Node-RED 통신
- 장시간 안정성 및 사용자 접근성 평가
- 능동형 햅틱 별도 검증

환경 정보는 IO Cube에 연결된 CdS 조도 센서를
통해 수집한다.

등록된 BLE 배포본은 능동 모터 출력이 비활성화된
버전이며, 능동형 햅틱은 별도로 검증했다.

기존 BLE 호스트 시험은 9개 항목 모두 통과했다.


## Evidence

Results reported by the developer.
Raw measurement data and detailed evaluation records
are maintained separately if available.

Historical test records:
[BLE tests](../releases/2026-12-07-ble/DEMO_BLE_TEST_RESULTS.txt).
