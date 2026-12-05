# 데스크톱 전환 후 로드맵

2026-12-05 사용자 요구로 Store APPX 경로를 중단하고 ARM32 Windows desktop EXE로 전환했다.

| 순서 | 상태 | 완료 기준 |
|---|---|---|
| D0 native 빌드 | Cloud + Linux CI PASS, 동일 EXE SHA-256 확인 | 고정 도구·EXE·검사 보고·체크섬 |
| D1 기기 창 실행 | 창·진단 버튼 PASS, 종료 미확인 | Windows RT 8.1에서 창 열기와 구성요소 진단 관찰 |
| D2 일반 미디어 | PASS — 사용자 기기 영상·음성 출력 | 데스크톱 Media Foundation으로 공식 비보호 H.264/AAC 화면·음성 확인 |
| D3 보호 경로 가능성 | BLOCKED. 사용자 Surface RT에서 두 CENC 설정 모두 키 요청 전 보호 경로 검증 실패 | 공식 시험 라이선스 수락에 이어 보호 영상·음성 출력 검증 |
| D4 / 기존 M4 서비스 Go/No-Go | BLOCKED | Netflix의 허용된 접근, 호환 라이선스, 실제 보호 출력 |
| 이후 UI/트랙/성능 | D4 이후 | 실기기 근거를 갖춘 경량 구현 |

D3의 실기기 ETL을 Windows `tracerpt`로 읽었고 `Platform` 또는 `PlayAPI` 이벤트는 확인되지 않았다. 현재 보호 재생 경로는 보류한다. 다음 비교는 같은 Surface RT에서 브라우저가 Microsoft 공식 보호 샘플을 `com.microsoft.playready`로 재생할 수 있는지 확인하는 것이다. IE11과 다른 설치된 브라우저에도 같은 기준을 적용한다. [실기기 추적 결과](DESKTOP_LICENSE_TEST.md#기존-etl-다시-읽기) · [독립 비교 시험](DESKTOP_LICENSE_TEST.md#ie11-독립-비교-시험)

원본/포크·Store SDK 연구는 보존하지만 desktop DRM 가능성의 증거로 삼지 않는다. 별도 다중 서비스 프레임워크를 만들지 않는다. 실제 지원 플랫폼은 실기기 성공 이후에만 선언한다.
