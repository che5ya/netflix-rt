# Surface RT 보호 프로세스 소스 진단

`NetflixRT.DesktopPmpTopology.exe`는 Windows RT 8.1의 기본 보호 미디어 프로세스 안에서 Microsoft 공식 **Tears of Steel** CENC MP4를 엽니다. 이전 대조 시험에서 일반 세션과 보호 세션은 비보호 영상의 토폴로지 준비와 시작을 모두 보고했습니다. 두 보호 샘플은 데스크톱 프로세스에서 소스를 만든 뒤 보호 세션에 제출했을 때 `0xC00D36C4`가 발생했습니다. [Microsoft 보호 미디어 세션 문서](https://learn.microsoft.com/windows/win32/medfound/pmp-media-session)

1. 인터넷에 연결된 RT에서 ZIP을 풀고 새 EXE를 실행한 뒤 첫 창에서 **예**를 누릅니다. 프로그램은 Microsoft 샘플 약 30KB를 HTTPS로 내려받고 SHA-256을 검증합니다. [샘플 출처 및 체크섬](https://github.com/che5ya/netflix-rt/blob/main/docs/research/cenc-fixture.json)
2. **PMP Remote Source** 결과 창을 `Ctrl+C`로 복사합니다. `GET_PMP_HOST`와 `CREATE_PMP_RESOLVER`는 보호 프로세스의 호스트와 리졸버 개설 단계입니다. `REMOTE_RESOLVE_MEDIA_SOURCE`가 성공하면 그 리졸버가 파일을 열었습니다.
3. `SESSION_TOPOLOGY_READY`와 `SESSION_STARTED`는 토폴로지 준비와 세션 시작 이벤트입니다. 실제 화면에 영상이 보였다면 함께 기록합니다. `PMP_ENABLE_REQUEST`는 Windows의 콘텐츠 활성화 요청입니다. 이 진단은 자동 활성화 지원을 조회하고 요청을 취소합니다.

첫 창에서 **아니요**를 누르면 이전 비보호 대조 시험과 이전 보호 영상 시험을 선택할 수 있습니다. [비보호 샘플 출처 및 체크섬](https://github.com/che5ya/netflix-rt/blob/main/docs/research/clear-fixture.json)
