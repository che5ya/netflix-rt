# Surface RT 보호 영상 세션 진단

`NetflixRT.DesktopPmpTopology.exe`는 Windows RT 8.1의 보호 미디어 세션에 Microsoft 공식 테스트 영상 트랙을 연결합니다. Surface RT에서는 기존 SuperSpeedway 샘플이 보호 세션의 토폴로지 해석 단계에서 `0xC00D36C4`로 거절됐습니다. 이번 진단의 기본 샘플은 **Tears of Steel**의 640×288 H.264 CENC 영상 6초 분량입니다. [Microsoft PlayReady 2.0+ 테스트 콘텐츠](https://learn.microsoft.com/playready/advanced/testcontent/playready-2x-test-content)

1. 인터넷에 연결된 RT에서 ZIP을 풀고 EXE를 실행합니다. 샘플 다운로드 확인창에서 **예**를 누릅니다. EXE가 원본 초기화 조각과 영상 조각 3개를 HTTPS로 내려받고, 순서대로 결합한 30,529바이트의 SHA-256을 검증합니다. [샘플 출처 및 체크섬](https://github.com/che5ya/netflix-rt/blob/main/docs/research/cenc-fixture.json)
2. **PMP CENC** 결과 창을 `Ctrl+C`로 복사합니다. `FIXTURE_TEARS_OF_STEEL_CENC`가 새 샘플 확인을 뜻합니다. `PMP_TOPOLOGY_READY`는 토폴로지 연결 완료이며, `PMP_SESSION_STARTED`는 보호 세션 시작 이벤트입니다. 화면에 영상이 보였다면 함께 기록합니다.
3. `PMP_ENABLE_REQUEST`는 Windows의 콘텐츠 활성화 요청입니다. 이 진단은 자동 활성화 지원을 조회하고 그 요청을 취소합니다. 실패할 경우 `DOWNLOAD_MICROSOFT_CENC` 또는 `PMP_EVENT_STATUS`가 포함된 전체 결과를 전달합니다.

로컬 파일은 확인창에서 **아니요**를 선택해 엽니다. 이 경로는 SHA-256이 일치하는 CENC 시험 파일과 이전 `SuperSpeedway_720_230.ismv`를 인식합니다. ZIP에는 영상 파일이 포함되어 있지 않습니다. [기존 Microsoft 샘플](https://test.playready.microsoft.com/smoothstreaming/SSWSS720H264PR/SuperSpeedway_720_230.ismv)
