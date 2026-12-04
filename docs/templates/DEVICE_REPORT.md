# Surface RT 시험 보고서

- 날짜/시간대:
- 소스 commit 또는 공유 소스 checksum:
- 장치 모델 / OS 버전 / ARM32:
- 탈옥 상태와 확인 방법(상태 변경 금지):
- 빌드 PC OS / VS / MSBuild / Windows SDK / PlayReady SDK / Smooth SDK:
- SDK 출처·서명 검증·ARM 구성·EULA 검토: PASS / FAIL / BLOCKED / NOT_RUN
- APPX SHA-256 / 아키텍처·manifest·서명 검증 결과(키/개인정보 제외):
- 공식 콘텐츠 출처 / SHA-256 / container / codecs / 길이 / 해상도:
- 보호 형식 / SDK 관찰 클라이언트 버전 / 요청한 공식 테스트 조건:
- 네트워크·TLS 연결 결과(본문/토큰/민감 URL 제외):

| 등급 | 결과 | 증거/차단 원인 |
|---|---|---|
| ARM_BUILD_VERIFIED | NOT_RUN | |
| RT_INSTALL_VERIFIED | NOT_RUN | |
| RT_MEDIA_VERIFIED | NOT_RUN | |
| RT_DRM_VERIFIED | NOT_RUN | |
| NETFLIX_PLAYBACK_VERIFIED | NOT_RUN | M4 별도 |

| 사례 | 결과 | 관찰 |
|---|---|---|
| T-001 비보호 출력 | NOT_RUN | 화면 / 음성 각각 기록 |
| T-002 보호 출력 | NOT_RUN | 초기화 / 정상 라이선스 / 화면 / 음성 각각 기록 |
| T-003 오류 복구 | NOT_RUN | 예상 오류와 실제 오류, 미재생/복구/로그 확인 |

- 실제 연속 재생 시간 / 일시정지·재개 / 탐색 / 종료:
- 앱 메모리 / 시스템·미디어 메모리 / 측정 도구:
- 안전한 stage/category/numeric HRESULT:
- 재현 명령/단계와 exit code:
- 실패/미실행/스킵/차단 이유:
- 다음 행동 / Go 또는 No-Go:

비밀번호, 쿠키, 토큰, 장치 고유 ID, 라이선스 challenge/response, 개인 서명키, 전체 파일 경로, 보호 콘텐츠를 첨부하지 않는다. 예상 거부 T-003 PASS와 정상 DRM 출력 PASS는 다르다.
