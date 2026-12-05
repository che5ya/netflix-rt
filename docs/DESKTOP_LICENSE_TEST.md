# Surface RT PlayReady CENC 초기화 데이터 시험

`NetflixRT.DesktopLicense.exe`는 Windows RT 8.1의 PlayReady 모듈에 Microsoft 공식 **Tears of Steel**의 원본 CENC 초기화 데이터를 전달합니다. 앱이 재생 토폴로지를 만들기 전에 세션을 열어 테스트 라이선스 요청이 생성되는지, 서버 응답이 수락되는지 확인합니다. [Windows 8.1 키 세션 API](https://learn.microsoft.com/windows/win32/api/mfmediaengine/nf-mfmediaengine-imfmediakeys-createsession)

1. 인터넷에 연결된 RT에서 ZIP을 풀고 `NetflixRT.DesktopLicense.exe`를 실행합니다. 첫 창에서 **예**를 누릅니다.
2. EXE는 공식 초기화 조각 1,894바이트를 다운로드하고 SHA-256을 검증합니다. 그 안의 원본 PlayReady PSSH 892바이트를 사용합니다. 콜백을 기다리는 동안 진행 창을 닫으면 시험이 취소됩니다. [공식 샘플 출처와 체크섬](https://github.com/che5ya/netflix-rt/blob/main/docs/research/cenc-fixture.json)
3. **CENC Init Data** 결과 창을 `Ctrl+C`로 복사합니다. `WAIT_LICENSE_CHALLENGE`는 Windows가 요청 데이터를 제공할 때까지 기다린 결과입니다. `TEST_LICENSE_HTTPS`와 `CDM_UPDATE`는 공식 서버 응답과 Windows 전달 단계입니다. `LICENSE_ACCEPTED`는 모듈의 새 라이선스 수락 이벤트, `LICENSE_ALREADY_AVAILABLE`은 기존 라이선스 사용 가능 이벤트입니다.

시험 범위는 라이선스 교환과 수락 이벤트입니다. Windows는 `%LOCALAPPDATA%\NetflixRT-PlayReady-Test`를 시험 저장소로 사용합니다. 앱은 Microsoft 공식 서버에 비영구 테스트 라이선스를 요청합니다. 첫 창에서 **아니요**를 선택하면 기존 SuperSpeedway 파일 기반 시험을 실행할 수 있습니다. [Microsoft 시험 파일 안내](https://learn.microsoft.com/playready/advanced/testcontent/playready-2x-test-content) · [공식 테스트 라이선스 서버](https://learn.microsoft.com/playready/advanced/testservers/playready-test-server-service)
