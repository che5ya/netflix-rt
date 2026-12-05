# Surface RT PlayReady 호환성 시험

`NetflixRT.DesktopPlayReady.exe`는 Windows RT 8.1 데스크톱에서 PlayReady 지원을 조회하고 Microsoft 시험 파일을 보호 소스로 인식하는지 확인합니다. 이전 실기기 시험에서는 Windows 보호 프로세스의 미디어 세션을 열고 닫는 데 성공했습니다.

1. ZIP을 풀고 `NetflixRT.DesktopPlayReady.exe`를 RT에 복사합니다.
2. 5.5 MB짜리 Microsoft 공식 샘플을 받아 RT의 로컬 폴더나 USB에 저장합니다. 파일 이름의 `.ismv`를 유지합니다. [SuperSpeedway_720_230.ismv 다운로드](https://test.playready.microsoft.com/smoothstreaming/SSWSS720H264PR/SuperSpeedway_720_230.ismv)
3. EXE를 실행해 샘플을 선택합니다. 결과 창에서 `Ctrl+C`를 눌러 내용 전체를 복사합니다. `PLAYREADY_TYPE`, `SOURCE_PROTECTION` 또는 실패 단계와 `0x…` 코드가 중요합니다.

`PLAYREADY_TYPE: YES`는 데스크톱 Media Engine이 PlayReady 키 시스템에서 샘플의 H.264/AAC MIME 형식을 지원한다고 보고한 결과입니다. `SOURCE_PROTECTION: REQUIRED`는 파일 소스가 보호 환경을 요구한다고 보고한 결과입니다. 라이선스와 실제 보호 출력은 후속 시험에서 확인합니다.

2026-12-05 사용자 Surface RT에서 두 결과를 모두 확인했습니다. 이어지는 시험은 Microsoft 공식 테스트 라이선스 요청과 Windows의 수락입니다. [라이선스 시험 안내](DESKTOP_LICENSE_TEST.md)

샘플 SHA-256은 `7a7a9b7384cd7107ccac2df62c0c99bd3dcf3afd73baf2f8afc5bf99610cf69d`입니다. 이 파일은 224×128 영상과 스테레오 AAC 음성을 담은 약 121초짜리 암호화 스트림입니다. [Microsoft PlayReady 2.x 테스트 콘텐츠](https://learn.microsoft.com/playready/advanced/testcontent/playready-2x-test-content)
