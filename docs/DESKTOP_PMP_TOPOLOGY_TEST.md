# Surface RT 미디어 세션 대조 시험

`NetflixRT.DesktopPmpTopology.exe`는 Windows RT 8.1에서 동일한 비보호 영상을 일반 미디어 세션과 보호 미디어 세션으로 차례로 재생합니다. 사용자 Surface RT에서 이전에 재생된 **Lady Washington**의 H.264 영상 트랙과 같은 EVR 토폴로지를 두 세션에서 사용합니다. 앞서 SuperSpeedway와 Tears of Steel은 보호 세션의 토폴로지 해석에서 `0xC00D36C4`를 받았습니다.

1. 인터넷에 연결된 RT에서 ZIP을 풀고 EXE를 실행합니다. 첫 창에서 **예**를 누르면 약 2.7MB의 Microsoft 공식 비보호 샘플을 받고 SHA-256을 검증합니다. 다운로드에 실패하면 기존 `LadyWashington_MultiLang.mp4`를 선택할 수 있습니다. [비보호 샘플 원본](https://raw.githubusercontent.com/microsoftarchive/msdn-code-gallery-microsoft/21cb9b6bc0da3b234c5854ecac449cb3bd261f29/Official%20Windows%20Platform%20Sample/Windows%208.1%20Store%20app%20samples/99866-Windows%208.1%20Store%20app%20samples/HTML%20media%20playback%20sample/JavaScript/media/LadyWashington_MultiLang.mp4)
2. **일반 미디어 세션**과 **보호 미디어 세션** 창을 차례로 관찰합니다. 세션이 시작되면 각각 최대 약 5초간 확인합니다. 어느 창에서 영상이 보였는지 기록합니다.
3. **PMP Control** 결과 창을 `Ctrl+C`로 복사합니다. `CLEAR_STANDARD_SESSION`과 `CLEAR_PMP_SESSION`에 각 세션의 결과가 표시됩니다. `SESSION_TOPOLOGY_READY`는 연결 완료, `SESSION_STARTED`는 시작 이벤트입니다. 실패하면 `SESSION_FAILED_EVENT`와 `SESSION_EVENT_STATUS`를 확인합니다.

첫 창에서 **아니요**를 누르면 이전 보호 영상 시험을 실행할 수 있습니다. 기본 보호 샘플은 **Tears of Steel** CENC입니다. `PMP_ENABLE_REQUEST`가 기록되면 Windows의 콘텐츠 활성화 요청을 조사하고 취소합니다. [보호 샘플 출처 및 체크섬](https://github.com/che5ya/netflix-rt/blob/main/docs/research/cenc-fixture.json)
