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

D3의 실기기 ETL에서 `Platform`과 `PlayAPI` 이벤트는 확인되지 않았다. 같은 Surface RT의 IE11, Varan, Venetium에서도 공식 PlayReady 샘플이 재생되지 않았다. IE11은 PlayReady 키 시스템 접근을 승인했고 F12 기록에는 샘플 다운로드만 표시됐다. 현재 데스크톱 보호 재생 경로는 보류한다. [실기기 추적 결과](DESKTOP_LICENSE_TEST.md#기존-etl-다시-읽기) · [IE11 네트워크 확인 결과](DESKTOP_LICENSE_TEST.md#ie11-네트워크-확인-결과)

Venetium과 Varan의 보호 재생 포팅은 별도 타당성 검토 과제다. IE11 DEBUG에서 키 세션 생성과 `NeedKey`를 확인했고 이후 라이선스 메시지와 키 적용은 미확인이다. 재개 기준은 같은 Surface RT에서 공식 시험 라이선스 수락과 보호 영상 재생을 확인하거나, 실패 지점을 특정할 새로운 진단 근거를 확보하는 것이다. 현재 Chromium의 Windows 보호 재생 구현은 RT 8.1 ARM32에서 사용할 수 없는 플랫폼 조건을 요구한다. [Venetium과 Chromium 150 소스 검토](PLAYREADY_RESEARCH.md#venetium과-chromium-150의-playready-경로) · [Venetium Issue #10](https://github.com/hamed7ir/venetium/issues/10)

IE11 오류의 하위 코드와 PlayReady 초기화 통신 문서를 근거로, 기존 실기기 로그에서 시험 시각의 DNS 시간 초과 이벤트를 조회할 수 있다. 이 확인으로 특정 호스트의 오류를 찾으면 초기화 통신 여부를 조사할 수 있다. [기존 Windows DNS 기록 확인](DESKTOP_LICENSE_TEST.md#기존-windows-dns-기록-확인)

원본/포크·Store SDK 연구는 보존하지만 desktop DRM 가능성의 증거로 삼지 않는다. 별도 다중 서비스 프레임워크를 만들지 않는다. 실제 지원 플랫폼은 실기기 성공 이후에만 선언한다.
