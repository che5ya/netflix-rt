# 호환성 / 검증 등급

2026-12-04 KST. `PASS`는 해당 행의 범위에만 적용한다.

| 검증 등급 | 결과 | 증거 / 다음 조건 |
|---|---|---|
| SOURCE_REVIEWED | PASS (한정 범위) | 4개 upstream의 지정 파일, 공식 문서·8.1 media 샘플, 자체 PoC 초안 |
| HOST_TESTED | PASS | 순수 C# 5 로직, 14 passed / 0 failed, Linux .NET 8.0.428 |
| ARM_BUILD_VERIFIED | BLOCKED (최종 검증 미완료) | ARM EXE/APPX 생성 로그는 사용자 제공 CI 로그로 확인. 후처리 단계 지연으로 취소, 종료 검증 보고 없음 |
| RT_INSTALL_VERIFIED | BLOCKED | 검증된 APPX 업로드 없음, 물리 Surface RT 접근 없음 |
| RT_MEDIA_VERIFIED | BLOCKED | T-001 실기기 실행 전 |
| RT_DRM_VERIFIED | BLOCKED | SDK ARM/초기화/정상 라이선스/실기기 미검증 |
| NETFLIX_PLAYBACK_VERIFIED | NOT_RUN | M4 미통과, 서비스 구현 안 함 |

## 지원 후보 API

| 기능 | 사용/평가 | 상태 |
|---|---|---|
| C# 순수 상태/진단 | C# 5 문법, System 기본 타입 | 호스트 실행 PASS, Store API surface는 ARM 빌드 대기 |
| XAML MediaElement / 파일 선택 | 공식 8.1 sample 구조 + 실제 설치된 SDK | ARM 컴파일 출력 로그 확인, 실기기 NOT_RUN |
| PlayReady SDK namespace | Microsoft.Media.PlayReadyClient | 공식 2.11.2154.0 WinMD에서 76개 타입 확인, adapter 호출/실기기 미검증 |
| Windows.Media.Protection.PlayReady | Windows 10 경로 | RT 앱에 도입 안 함 |
| AdaptiveMediaSource | Windows 10 계열 | RT 해결책에서 제외 |
| Smooth Streaming | 8.1 SDK 후보 | ARM/보호 경로 미검증 |
| MPEG-DASH | 독립적인 M3c 게이트 | 지원을 가정하지 않음 |
| TLS/인증서/출력보호/탈옥 영향 | 실기기 필수 | NOT_RUN |

현재 일반 사용자에게 지원한다고 선언할 플랫폼/재생 조합은 없다. 목표 플랫폼과 실제 검증된 지원 플랫폼을 구분한다. 실패는 `FAIL`, 수행하지 않은 실험은 `NOT_RUN`, 선행 조건 때문에 진행할 수 없으면 `BLOCKED`로 기록한다. `SOURCE_REVIEWED`도 모든 dependency/API의 완전한 감사라는 뜻이 아니다.
