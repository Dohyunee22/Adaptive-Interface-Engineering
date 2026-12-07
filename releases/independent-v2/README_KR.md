# Accessible Dial — 독립 개발 포트폴리오

**Adaptive Interface Engineering · Bauhaus White Edition**
회전 중심 인터페이스 설계, C++ 상태 머신, 오프라인 소프트웨어 검증.

[English](README.md) · [검증 기록](docs/VALIDATION.md) · [기여 범위](docs/CONTRIBUTIONS.md)

## 01. 최초 디자인 콘셉트

![Accessible Dial 원본 UI 보드](docs/assets/original-ui-board.png)

원본 UI 보드는 시각적 설계와 조작 체계의 출발점이며 실물 구현 완료를 의미하지 않는다.

## 02. 개발 이력 및 원본 기여

| 단계 | 기여 범위 |
| --- | --- |
| 최초 구상 | 저장소 작성자: 원본 디자인 보드, 회전 중심 UI 및 시스템 아키텍처 설계 |
| 중간 점검 V2 — 2026-12-05 | 작성자 설명 기준 V2 전체를 단독 설계·구현·검증하고 문서화하여 전달 |
| 후속 팀 개발 | V2를 참고 자료로 활용; 후속 팀 기여를 개인 기여로 귀속하지 않음 |
| 후속 통합 — 2026-12-07 | 작성자: 소프트웨어 병합 및 통합 디버깅; 공동 구현물과 상세 팀 증거는 공개하지 않음 |

49개 파일로 구성된 V2 원본 전체는 별도로 보존하며 이 저장소에는 포함하지 않는다. 장치별 진단 도구와 원시 증거는 비공개로 유지한다. 이후 공유 코드를 가져오지 않고 독립 오프라인 소스 스냅샷만 재현한다. 제3자 라이선스는 별도로 준수한다.

## 03. 독립 개발 범위

- 바우하우스 기반 White Edition UI, 16페이지·89개 메뉴 라벨.
- C++ 회전 중심 상태 머신 및 각도 입력 어댑터.
- 밝기 설정, 타이머·스톱워치, Matrix·음향 UI, 상황 인지 기반 가상 서비스.
- CSV Replay, WASM 기반 SIL, 가상 수신기와 ACK 상태 검증.
- 2026-12-05 중간 점검용 Angle Input Porting Kit V2 작성 및 전달.
- 이후 팀 통합·디버깅에 참여한 경험은 기여 사실만 기록하고 공동 구현물은 배포하지 않는다.

## 04. 아키텍처 (오프라인 범위)

```mermaid
flowchart LR
    A[합성 각도 CSV] --> B[각도 입력 어댑터]
    B --> C[C++ 회전 UI 상태 머신]
    C --> D[가상 화면 상태]
    C --> E[가상 수신기 및 ACK]
    E --> C
```

실제 시스템의 Sender/Receiver 역할 분리를 바탕으로 구성된 독립 SIL 코어이다. 대상 보드 펌웨어와 물리 출력 제어는 포함하지 않는다.

## 05. 실행

Node.js가 필요하며 C++ 컴파일러가 있으면 native 시험도 실행한다. 실물 장치 없이 시험한다.

```bash
cd sil
bash test.sh
node replay.cjs samples/synthetic_wrap_degrees.csv degrees normal
```

## 06. 검증 및 출처

[V2 당시 시험 기록](docs/V2_HISTORICAL_TEST_RESULTS.txt) · [검증 기록](docs/VALIDATION.md) · [소스 출처](sil/SOURCE_PROVENANCE.tsv)

## 07. 공개 범위

중간 점검 V2와 원본 디자인을 기반으로 별도 구성했다. 팀 인수인계 ZIP, 공동 구현 펌웨어, 팀 원본 로그, 능동 모터 제어 코드는 포함하지 않는다. 출처 기록은 기존 보관본과의 일치 기록이며 저작권이나 공개 권한을 확정하지 않는다. 공개 전 기존 라이선스와 권리를 확인해야 한다. 이 패키지는 기존 원격 저장소의 과거 커밋을 삭제하거나 비공개 전환하지 않는다.
