# Surface RT PlayReady CENC 보호 경로 시험

`NetflixRT.DesktopLicense.exe`는 Microsoft 공식 **Tears of Steel**의 CENC 초기화 조각과 영상 조각 3개를 Windows RT 8.1 스트리밍 버퍼에 넣습니다. 기본 설정과 `MF_MEDIA_ENGINE_USE_PMP_FOR_ALL_CONTENT` 옵션을 추가한 설정을 같은 조각으로 비교했습니다. 사용자 Surface RT에서 두 설정 모두 버퍼를 열고 초기화 조각을 제출한 뒤 보호 재생 경로 검증 오류 `0xC00D715B`를 반환했습니다. 두 시험에서 키 요청 콜백은 관찰되지 않았습니다. [실기기 시험 기록](CHECKPOINT.md#다음-게이트) · [Microsoft 보호 미디어 경로 옵션](https://learn.microsoft.com/windows/win32/api/mfmediaengine/ne-mfmediaengine-mf_media_engine_protection_flags)

1. 인터넷에 연결된 RT에서 ZIP을 풀고 `NetflixRT.DesktopLicense.exe`를 실행한 뒤 첫 창에서 **예**를 누릅니다. 초기화 조각과 영상 조각의 합계는 약 30KB입니다. EXE가 원본의 SHA-256을 검증합니다. [공식 샘플 출처와 체크섬](https://github.com/che5ya/netflix-rt/blob/main/docs/research/cenc-fixture.json)
2. **CENC PMP** 결과 창을 `Ctrl+C`로 복사합니다. `MEDIA_ENGINE_PROTECTION_FLAGS 0x00000003`은 이 시험의 설정입니다. `MSE_FRAGMENTS_READY`는 조각을 모두 넣었다는 뜻이고, `MSE_NEED_KEY_OBSERVED 0x00000000`은 Windows의 키 요청 콜백을 확인했다는 뜻입니다.
3. `WAIT_LICENSE_CHALLENGE`는 PlayReady가 서버에 보낼 요청을 생성했는지 확인하는 단계입니다. `LICENSE_ACCEPTED`는 Windows의 새 라이선스 수락 이벤트입니다. 콜백을 기다리는 동안 진행 창을 닫으면 시험을 취소합니다.

Windows는 `%LOCALAPPDATA%\NetflixRT-PlayReady-Test`를 시험 저장소로 사용합니다. 앱은 요청이 생성되면 Microsoft 공식 서버에 비영구 테스트 라이선스를 요청합니다. 첫 창에서 **아니요**를 누르면 이전 기본 CENC 스트리밍 설정, 초기화 데이터 단독 시험, SuperSpeedway 파일 시험을 선택할 수 있습니다. [공식 테스트 라이선스 서버](https://learn.microsoft.com/playready/advanced/testservers/playready-test-server-service)

## 다음 진단 — Windows 추적 공급자 확인

두 설정에서 재현된 `0xC00D715B`만으로는 Windows가 어느 구성 요소를 거절했는지 알 수 없습니다. Surface RT의 명령 프롬프트(`cmd`)에서 아래 조회를 한 번 실행해 미디어 관련 ETW 공급자가 표시되는지 확인합니다. 이 명령은 공급자 목록을 조회합니다. SDK 설치와 진단 EXE 재실행은 필요 없습니다. [Microsoft 공급자 조회 명령](https://learn.microsoft.com/windows-server/administration/windows-commands/logman-query)

```bat
logman query providers | findstr /i /l /c:"MediaFoundation" /c:"Media Foundation" /c:"MediaProtection" /c:"Media Protection" /c:"PlayReady"
```

일치하는 줄이 있으면 공급자 이름과 GUID를 기록합니다. 빈 출력이나 명령 오류도 결과로 기록합니다. 이 기기에서 조회와 추적은 아직 확인되지 않았습니다. 관련 공급자가 확인되면 기존 CENC PMP 진단을 한 번 실행하는 동안 해당 공급자의 오류를 확인합니다. 진행 기록에는 공급자 이름, 이벤트 ID 및 오류 코드만 남깁니다. 원본 ETL과 이벤트 본문은 기기에 보관합니다. [Microsoft ETW 개요](https://learn.microsoft.com/windows/win32/etw/about-event-tracing)
