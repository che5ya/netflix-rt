# Surface RT PlayReady 테스트 라이선스 시험

`NetflixRT.DesktopLicense.exe`는 Windows RT 8.1의 PlayReady에 Microsoft 공식 샘플의 테스트 라이선스를 요청하고, Windows가 응답을 수락하는지 확인합니다.

이전 실기기 시험에서 `SET_PROTECTED_SOURCE`는 성공했고 콜백 대기 중 `WAIT_LOADED_METADATA 0x80004021 (CO_E_NOT_SUPPORTED)`가 기록됐습니다. 이번 빌드는 Win32 메시지와 콜백을 처리하면서 메타데이터를 기다린 뒤 PlayReady 키를 연결합니다.

1. 인터넷에 연결된 RT에 ZIP을 풀고 `NetflixRT.DesktopLicense.exe`를 실행합니다.
2. 앞서 검사한 `SuperSpeedway_720_230.ismv`를 선택합니다. EXE가 내려받은 원본의 SHA-256을 검사합니다. [Microsoft 샘플 다시 받기](https://test.playready.microsoft.com/smoothstreaming/SSWSS720H264PR/SuperSpeedway_720_230.ismv)
3. Microsoft 공식 서버에 라이선스 요청을 보내는 확인창에서 **예**를 누릅니다. 잠시 **라이선스 시험 진행 중** 창이 열린 뒤 **Win32 Wait** 결과 창이 표시됩니다. 콜백을 기다리는 동안 진행 창을 닫으면 시험이 취소됩니다.
4. 결과 창을 `Ctrl+C`로 복사합니다. `LICENSE_ACCEPTED`가 표시되면 보호 모듈이 새 요청의 응답을 수락한 상태입니다. `LICENSE_ALREADY_AVAILABLE`은 Windows가 기존 라이선스를 보고한 상태입니다. `WAIT_LOADED_METADATA 0x800705B4`는 콜백 대기 시간 초과이고 `WIN32_NOTIFY_WAIT`는 대기 API 오류입니다. 그 밖의 오류는 결과 창에 표시된 단계와 숫자를 전달합니다.

이 프로그램은 정상 라이선스 요청과 응답 수락까지 시험합니다. Windows는 `%LOCALAPPDATA%\NetflixRT-PlayReady-Test`를 이 시험의 전용 저장소로 사용합니다. `PMP_ENABLE_CALLBACK`은 Windows가 이 시험의 EME 요청 경로 외에 별도의 콘텐츠 활성화를 요구한 경우에 표시됩니다.

샘플 SHA-256 `7a7a9b7384cd7107ccac2df62c0c99bd3dcf3afd73baf2f8afc5bf99610cf69d`. Microsoft 공개 테스트 라이선스는 공식 2.x 샘플에 안내된 비영구 설정을 사용합니다. [Microsoft 시험 파일 안내](https://learn.microsoft.com/playready/advanced/testcontent/playready-2x-test-content) · [공식 테스트 라이선스 서버](https://learn.microsoft.com/playready/advanced/testservers/playready-test-server-service)
