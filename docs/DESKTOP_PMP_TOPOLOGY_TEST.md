# Surface RT 보호 영상 세션 진단

`NetflixRT.DesktopPmpTopology.exe`는 Microsoft 공식 보호 샘플의 영상 트랙을 Windows RT 8.1의 보호 미디어 세션과 Enhanced Video Renderer에 연결합니다. 기기에서 Media Engine이 소스를 전달받은 뒤에도 `MF_E_UNSUPPORTED_BYTESTREAM_TYPE`을 반환한 결과를 바탕으로, 이 시험은 직접 구성한 Media Foundation 토폴로지를 사용합니다.

1. RT의 로컬 드라이브에 ZIP을 풀고 EXE를 실행합니다.
2. 이전에 사용한 `SuperSpeedway_720_230.ismv`를 선택합니다. 원본 파일의 SHA-256이 일치해야 합니다. [Microsoft 공식 샘플](https://test.playready.microsoft.com/smoothstreaming/SSWSS720H264PR/SuperSpeedway_720_230.ismv)
3. **PMP Topology** 결과 창을 `Ctrl+C`로 복사합니다. `PMP_TOPOLOGY_READY`는 보호 세션의 토폴로지 연결 완료이며, `PMP_SESSION_STARTED`는 세션의 시작 이벤트입니다. 실제 화면에 영상이 보이면 그 결과도 함께 기록합니다.
4. `ACTIVATE_CONTENT_ENABLER`가 표시되면 Windows가 콘텐츠 활성화를 요청했습니다. 이 진단은 자동 활성화 지원을 조회하고 그 요청을 취소합니다. 오류가 있으면 `PMP_FAILED_EVENT`와 `PMP_EVENT_STATUS` 숫자를 전달합니다.

시험 대상은 영상 트랙입니다. 라이선스 요청이나 활성화 작업은 후속 단계입니다.
