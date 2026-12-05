# Surface RT 보호 미디어 세션 시험

`NetflixRT.DesktopPmp.exe`는 Windows RT 8.1 데스크톱 프로세스에서 Windows의 보호 미디어 세션을 생성하고 종료할 수 있는지 검사합니다. 이전 시험에서는 같은 기기의 데스크톱에서 비보호 MP4의 영상과 음성이 모두 출력됐습니다.

1. ZIP을 풀고 Surface RT에서 `NetflixRT.DesktopPmp.exe`를 실행합니다.
2. 확인창에서 **예**를 누릅니다. 별도 영상 파일이나 계정 없이 시험할 수 있습니다.
3. 결과 창에서 `Ctrl+C`를 눌러 `MF_STARTUP`, `PMP_CREATE`, `PMP_SHUTDOWN` 등 표시된 줄을 복사합니다. 오류가 있으면 해당 단계의 `0x…` 코드도 함께 확인합니다.

`PMP_SESSION: PASS`는 기본 보호 프로세스의 세션을 열고 닫은 결과입니다. 이 단계 이후에 PlayReady 콘텐츠 초기화, 정상 라이선스 발급, 영상·음성 출력을 검증합니다.

2026-12-05 사용자 기기에서 초기화, 세션 생성·종료, Media Foundation 종료가 모두 성공했습니다. 이어지는 시험은 공식 보호 소스 인식과 Windows의 키 시스템 지원 조회입니다. [PlayReady 호환성 시험](DESKTOP_PLAYREADY_TEST.md)

프로그램은 System32의 `mfplat.dll`과 `mf.dll`을 로드하고 COM과 Media Foundation을 초기화합니다. `MFCreatePMPMediaSession`에는 플래그 `0`을 사용해 Windows의 기본 보호 프로세스를 요청합니다. 결과는 단계, HRESULT, 콘텐츠 처리 객체 반환 여부만 표시합니다. [Microsoft의 세션 API 문서](https://learn.microsoft.com/windows/win32/api/mfidl/nf-mfidl-mfcreatepmpmediasession) · [보호 프로세스 옵션](https://learn.microsoft.com/windows/win32/api/mfidl/ne-mfidl-mfpmpsession_creation_flags)
