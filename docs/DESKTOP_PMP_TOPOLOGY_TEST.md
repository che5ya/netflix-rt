# Surface RT 보호 프로세스 출력 대조 시험

`NetflixRT.DesktopPmpTopology.exe`는 Windows RT 8.1의 보호 프로세스 안에서 **Lady Washington 비보호 영상**과 Microsoft 공식 **Tears of Steel 보호 AAC 음성**을 차례로 엽니다. 이전 시험에서 리졸버는 보호 CENC 영상을 열었고, 후속 토폴로지 설정 이벤트는 `0x8000FFFF`를 반환했습니다. [Microsoft 보호 미디어 세션 문서](https://learn.microsoft.com/windows/win32/medfound/pmp-media-session)

1. 인터넷에 연결된 RT에서 ZIP을 풀고 새 EXE를 실행한 뒤 첫 창에서 **예**를 누릅니다. 프로그램은 두 샘플을 HTTPS로 내려받고 SHA-256을 검증합니다. 각 시험 창이 자동으로 닫힐 때까지 기다립니다. [보호 AAC 샘플 출처 및 체크섬](https://github.com/che5ya/netflix-rt/blob/main/docs/research/cenc-audio-fixture.json)
2. **PMP Remote Outputs** 결과 창을 `Ctrl+C`로 복사합니다. `REMOTE_PMP_CLEAR_VIDEO`와 `REMOTE_PMP_CENC_AUDIO`에 각 시험의 결과가 따로 기록됩니다. 비보호 영상이 보이거나 보호 음성이 들렸다면 함께 기록합니다.
3. `REMOTE_RESOLVE_MEDIA_SOURCE`는 보호 프로세스 안에서 파일을 해석한 결과입니다. `SESSION_TOPOLOGY_READY`와 `SESSION_STARTED`는 연결 완료와 시작 이벤트입니다. `PMP_ENABLE_REQUEST`는 콘텐츠 활성화 요청이며 이 진단은 자동 활성화 지원을 조회하고 그 요청을 취소합니다.

첫 창에서 **아니요**를 누르면 이전 보호 영상 시험과 비보호 대조 시험을 선택할 수 있습니다. [비보호 샘플 출처 및 체크섬](https://github.com/che5ya/netflix-rt/blob/main/docs/research/clear-fixture.json)
