# PlayReady / 미디어 경로 조사

조사일: 2026-12-04 KST. 공식 설명, 실제 설치/호출, 실기기 결과를 구별한다.

## 확보한 근거

Microsoft 공식 문서 저장소 [MicrosoftDocs/PlayReady](https://github.com/MicrosoftDocs/PlayReady/tree/6205043b52d52ad0e0a6628c8820c3cae1897080)의 commit `6205043b52d52ad0e0a6628c8820c3cae1897080`을 읽었다.

| 공식 원본 경로 | 확인한 내용 | 한계 |
|---|---|---|
| [Docs/Overview/playready-on-windows.md](https://github.com/MicrosoftDocs/PlayReady/blob/6205043b52d52ad0e0a6628c8820c3cae1897080/Docs/Overview/playready-on-windows.md) | 8.1 Store SDK와 Windows 10 UWP 경로를 구분 | 설치 파일·ARM 라이브러리 미확보 |
| [Docs/Overview/developing-applications.md](https://github.com/MicrosoftDocs/PlayReady/blob/6205043b52d52ad0e0a6628c8820c3cae1897080/Docs/Overview/developing-applications.md) | OS 내장 클라이언트 사용 설명, 8.1 문서/샘플 링크 | SDK 재배포 EULA나 Netflix 접근 허가는 아님 |
| [Docs/Packaging/content-encryption-modes.md](https://github.com/MicrosoftDocs/PlayReady/blob/6205043b52d52ad0e0a6628c8820c3cae1897080/Docs/Packaging/content-encryption-modes.md) | Windows 8/8.1을 PlayReady 2.x 계열로 설명 | 이 Surface RT의 정확한 버전·신뢰 상태 미측정 |
| [Docs/Advanced/TestContent/playready-2x-test-content.md](https://github.com/MicrosoftDocs/PlayReady/blob/6205043b52d52ad0e0a6628c8820c3cae1897080/Docs/Advanced/TestContent/playready-2x-test-content.md) | clear/protected Smooth, DASH 테스트 스트림 | URL 생존·RT TLS·장치 디코딩 미확인 |
| [Docs/Advanced/TestServers/playready-test-server-service.md](https://github.com/MicrosoftDocs/PlayReady/blob/6205043b52d52ad0e0a6628c8820c3cae1897080/Docs/Advanced/TestServers/playready-test-server-service.md) | 공식 테스트 라이선스 서버와 테스트 조건 | 실제 라이선스 요청 안 함 |

`learn.microsoft.com`, `marketplace.visualstudio.com` 직접 HTTPS는 현재 Cloud proxy CONNECT 403으로 차단됐다. 이는 공급자가 SDK를 삭제했다는 증거가 아니다. 두 도메인의 허용을 환경 초안에 저장했으나 적용/게시는 별개다. GitHub의 공식 문서 원본은 정상 열람했다.

## 레거시 SDK: 아직 BLOCKED

- 공식 배포 후보: [Microsoft PlayReady Client SDK for Windows 8.1 Store Apps](https://marketplace.visualstudio.com/items?itemName=MicrosoftPlayReadyTeam.MicrosoftPlayReadyClientSDKforWindows81StoreApps).
- 공식 8.1 문서: [Developing PlayReady Windows Store and Web Apps](https://learn.microsoft.com/previous-versions/windows/apps/dn468834(v=ieb.10)).
- 공식 문서에 남은 샘플 링크: `https://code.msdn.microsoft.com/windowsapps/PlayReady-sample-for-bb3065e7` (다운로드/리다이렉트 미검증).
- Smooth Streaming 후보: [Windows 8.1 SDK listing](https://marketplace.visualstudio.com/items?itemName=Cenkd.MicrosoftSmoothStreamingClientSDKforWindows81). 게시자/서명/EULA/ARM을 직접 확인하기 전 설치하지 않는다.

Windows PC에서 설치 파일의 Microsoft 출처·서명, 정확한 제품명·버전, SDKManifest.xml, WinMD의 `Microsoft.Media.PlayReadyClient` API, ARM 참조/런타임, 샘플, REDIST/EULA를 확인해야 한다. 핸드오프의 네임스페이스는 후보이며 이번에 실제 WinMD를 열어 확인한 것은 아니다. extension SDK 버전·activation GUID·서비스 요청 함수 서명을 코드에 추측해서 넣지 않았다.

Microsoft 문서의 OS 내장 클라이언트 사용료 설명은 SDK binary 재배포 권리를 포괄하지 않는다. SDK/샘플/프레임워크 패키지의 개별 조건과 ARM dependency의 배포 허용 범위를 설치된 원본에서 기록한다. NuGet의 현대 PlayReady/Windows 10 SDK를 대체재로 사용하지 않는다.

## Windows 8.1 프로젝트와 비보호 API

공식 archive [microsoftarchive/msdn-code-gallery-microsoft](https://github.com/microsoftarchive/msdn-code-gallery-microsoft/tree/21cb9b6bc0da3b234c5854ecac449cb3bd261f29), SHA `21cb9b6bc0da3b234c5854ecac449cb3bd261f29`를 읽었다.

기준 경로: `Official Windows Platform Sample/Windows 8.1 Store app samples/99866-Windows 8.1 Store app samples/XAML media playback sample/C#`.

- `BasicMediaPlayback.csproj`: 비 SDK-style, `AppContainerExe`, `TargetPlatformVersion=8.1`, `MinimumVisualStudioVersion=12`, WindowsXaml v12 C# targets. 이것은 설치된 SDK 검증이나 ARM 빌드 결과가 아니다.
- `Scenario1.xaml*`: `FileOpenPicker`, `StorageFile.OpenAsync`, `IRandomAccessStream`, `MediaElement.SetSource`, `AreTransportControlsEnabled`, `IsFullWindow` 사용.
- `Scenario2.xaml.cs`: `CurrentStateChanged`, `MediaElementState`, 재생/일시정지.
- `Scenario4.xaml*`/`Scenario5.xaml*`: `MediaOpened`, `MediaEnded`.
- PoC의 오류 이벤트·수명 처리까지 포함한 전체 WinRT 소스 컴파일은 실제 8.1 SDK에서 수행해야 한다. 소스 검토만으로 API/ARM 호환성을 확정하지 않는다.

## 스트림 후보와 구분

| 후보 | 문서상 형식 | 사용 순서 / 상태 |
|---|---|---|
| 공식 archive의 `HTML media playback sample/JavaScript/media/LadyWashington_MultiLang.mp4` | MP4, H.264 160×96 / AAC 4 tracks, 31.4314초 | 호스트 ffprobe 검사 완료, RT 재생 NOT_RUN |
| SuperSpeedway clear `.ism/Manifest` | H.264 720p, AAC, Smooth Streaming | Smooth SDK 확보 후 비보호 adaptive 비교 |
| SuperSpeedway protected `.ism/Manifest` | H.264 720p/AAC, AES-128 CTR, WRMHEADER 4.0 | T-002 후보, Smooth + PlayReady ARM 경로 필요 |
| Tears of Steel `.mpd` | CENC CTR, DASH | M3c 별도; 먼저 사용하지 않음 |

비보호 MP4의 고정 원본 URL과 SHA-256은 [clear-fixture.json](research/clear-fixture.json)에 있다. 실제 크기는 2,736,495 bytes다. 기본 출력 시험용이며 480p/720p 성능 목표를 입증하지 못한다. 파일은 저장소/소스 묶음에 포함하지 않았다.

공식 콘텐츠 문서의 정확한 후보 URL:

```text
http://test.playready.microsoft.com/smoothstreaming/SSWSS720H264/SuperSpeedway_720.ism/Manifest
http://test.playready.microsoft.com/smoothstreaming/SSWSS720H264PR/SuperSpeedway_720.ism/Manifest
https://test.playready.microsoft.com/media/profficialsite/tearsofsteel_4k.ism/manifest.mpd
https://test.playready.microsoft.com/service/rightsmanager.asmx
```

공식 문서에는 일부 오래된 콘텐츠의 embedded LA_URL이 더 이상 유효하지 않을 수 있다고 명시돼 있다. 승인된 테스트 서버의 문서화된 URL/조건만 사용하고 실제 응답과 클라이언트 지원을 확인한다. 문서의 HTTP 주소를 HTTPS로 바꾸어 같은 콘텐츠가 제공된다고 가정하지 않는다. HTTPS가 있는 경로에서는 TLS 검증을 유지한다. 테스트 전 리다이렉트/인증서/컨테이너/실제 코덱/길이/보안 수준/라이선스 조건을 기록한다. 현재 해당 서버 접근 및 라이선스 발급은 `NOT_RUN`이다.

Tears of Steel 항목은 제목의 4K, 설명의 1080p가 일치하지 않는다. 파일명이나 문서만으로 Surface RT 지원을 판단하지 않는다. 저해상도 공식 표현이 없으면 그 콘텐츠로 초기 성능 목표를 평가하지 않는다.

Smooth Streaming SDK가 MPD를 지원한다는 근거는 없다. `.ismv` 개별 파일을 일반 MP4로 취급하거나 보호된 DASH를 직접 `MediaElement.Source`에 넣으면 된다고 가정하지 않는다. Windows 10 `AdaptiveMediaSource`는 대상 플랫폼의 해법이 아니다. DASH의 보호 세그먼트 공급·seek·버퍼링·라이선스 결합이 8.1에서 지원되는지 별도 입증한다.

## 현재 판단

M0/M1 연구와 일반 미디어 스켈레톤 준비는 진행 가능. M1 SDK 항목과 M2/M3 실행은 레거시 SDK/Windows 실행기/실기기 결과 전까지 BLOCKED. M4는 미착수다. 탈옥 상태, 앱 설치 성공, MSL 로그인, 공식 DRM 테스트 성공 중 어느 것도 Netflix 접근 허용이나 재생 성공의 대체 증거가 아니다.
