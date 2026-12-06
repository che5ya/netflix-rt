# PlayReady / 미디어 경로 조사

> **2026-12-05 전환:** 아래 Store/APPX 내용은 과거 기록이다. 현재 배포 대상은 ARM32 desktop EXE이며 [데스크톱 빌드](DESKTOP_BUILD.md)와 [실행 안내](DESKTOP_QUICKSTART.md)를 우선한다. Store PlayReady SDK의 desktop 사용 가능성은 입증되지 않았다.

조사일: 2026-12-04 KST. 공식 설명, 실제 설치/호출, 실기기 결과를 구별한다.

## 확보한 근거

Microsoft 공식 문서 저장소 [MicrosoftDocs/PlayReady](https://github.com/MicrosoftDocs/PlayReady/tree/6205043b52d52ad0e0a6628c8820c3cae1897080)의 commit `6205043b52d52ad0e0a6628c8820c3cae1897080`을 읽었다.

| 공식 원본 경로 | 확인한 내용 | 한계 |
|---|---|---|
| [Docs/Overview/playready-on-windows.md](https://github.com/MicrosoftDocs/PlayReady/blob/6205043b52d52ad0e0a6628c8820c3cae1897080/Docs/Overview/playready-on-windows.md) | 8.1 Store SDK와 Windows 10 UWP 경로를 구분 | 실제 SDK 패키지는 아래 CI 검사로 별도 확인 |
| [Docs/Overview/developing-applications.md](https://github.com/MicrosoftDocs/PlayReady/blob/6205043b52d52ad0e0a6628c8820c3cae1897080/Docs/Overview/developing-applications.md) | OS 내장 클라이언트 사용 설명, 8.1 문서/샘플 링크 | SDK 재배포 EULA나 Netflix 접근 허가는 아님 |
| [Docs/Packaging/content-encryption-modes.md](https://github.com/MicrosoftDocs/PlayReady/blob/6205043b52d52ad0e0a6628c8820c3cae1897080/Docs/Packaging/content-encryption-modes.md) | Windows 8/8.1을 PlayReady 2.x 계열로 설명 | 이 Surface RT의 정확한 버전·신뢰 상태 미측정 |
| [Docs/Advanced/TestContent/playready-2x-test-content.md](https://github.com/MicrosoftDocs/PlayReady/blob/6205043b52d52ad0e0a6628c8820c3cae1897080/Docs/Advanced/TestContent/playready-2x-test-content.md) | clear/protected Smooth, DASH 테스트 스트림 | URL 생존·RT TLS·장치 디코딩 미확인 |
| [Docs/Advanced/TestServers/playready-test-server-service.md](https://github.com/MicrosoftDocs/PlayReady/blob/6205043b52d52ad0e0a6628c8820c3cae1897080/Docs/Advanced/TestServers/playready-test-server-service.md) | 공식 테스트 라이선스 서버와 테스트 조건 | 실제 라이선스 요청 안 함 |

초기에는 `learn.microsoft.com`, `marketplace.visualstudio.com`이 Cloud proxy CONNECT 403으로 차단됐지만 환경 게시 후 두 문서 사이트에 HTTP 200으로 접근했다. SDK CDN 및 GitHub artifact/log 전달 호스트는 별도 정책 대상이다. SDK 실물 검사는 GitHub Windows 실행기에서 수행했다.

## 실제 SDK 패키지 검사 — 2026-12-04 추가

GitHub `windows-2022` 실행기에서 공식 Marketplace 버전 **2.11.2154.0**을 다운로드하고 ZIP/VSIX 구조, SDKManifest, WinMD 메타데이터를 검사했다. 패키지 SHA-256: `f4e7fe938dea96ab282407cd79ff82621227adc895a31ef54f655680070f99f3` (4,709,450 bytes). 후속 실행에서 이 값을 고정해 검증한다.

- 실제 ARM framework 파일: `AppX/Retail/arm/Microsoft.Media.PlayReadyClient.arm.2.11.2154.0.appx`.
- SDKManifest: `MinVSVersion=12.0`, `MinOSVersion=6.3.0`, `MaxPlatformVersion=8.1`, `AppX-ARM` 명시.
- VSIX 설치 대상: `Microsoft.ExtensionSDK`, Windows `v8.1`, SDK 이름 `Microsoft.Media.PlayReadyClient`.
- WinMD에서 동일 namespace의 76개 타입을 읽었다. `IPlayReadyServiceRequest.BeginServiceRequest/NextServiceRequest`, `PlayReadyIndividualizationServiceRequest`, `PlayReadyLicenseAcquisitionServiceRequest`, `PlayReadyStatics.MediaProtectionSystemId` 등의 이름을 확인했다. 메서드 이름 확인만으로 완전한 시그니처/런타임 호출 검증을 대신하지 않는다.
- [기계 판독 가능한 검사 결과](research/playready-sdk-inspection.json). 검사 대상은 메타데이터이며 native SDK를 실행하지 않았다.

동봉 `EULA.rtf`도 Windows의 RTF reader로 읽었다. 1항은 Windows 프로그램 설계·개발·시험을 위한 설치/사용을 허용하고, 2항은 Windows Store 배포에 별도 개발자 조건을 적용한다. 3항은 소프트웨어 자체를 다른 사람이 복사하도록 게시하는 것을 제한한다. 이 문서만으로 SDK framework APPX의 일반 재배포를 허용한다고 판단하지 않는다. 자동 검사 결과에는 SDK 바이너리를 포함하지 않고, SDK 원본은 Microsoft에서 별도로 받는다. 법적 해석이나 공개 배포 허가를 확정한 것은 아니다.

**다운로드·패키지 검사 완료**와 **설치/ARM 빌드/RT DRM 미검증**을 구분한다. 기존의 SDK 확보 자체에 대한 불확실성은 이 검사로 갱신됐다. 다음 항목은 아직 설치/통합 단계의 조건이다.

## 레거시 도구 및 SDK 통합 조건

- 공식 배포 후보: [Microsoft PlayReady Client SDK for Windows 8.1 Store Apps](https://marketplace.visualstudio.com/items?itemName=MicrosoftPlayReadyTeam.MicrosoftPlayReadyClientSDKforWindows81StoreApps).
- 공식 8.1 문서: [Developing PlayReady Windows Store and Web Apps](https://learn.microsoft.com/previous-versions/windows/apps/dn468834(v=ieb.10)).
- 공식 문서에 남은 샘플 링크: `https://code.msdn.microsoft.com/windowsapps/PlayReady-sample-for-bb3065e7` (다운로드/리다이렉트 미검증).
- Smooth Streaming 후보: [Windows 8.1 SDK listing](https://marketplace.visualstudio.com/items?itemName=Cenkd.MicrosoftSmoothStreamingClientSDKforWindows81). 게시자/서명/EULA/ARM을 직접 확인하기 전 설치하지 않는다.

Windows 실행기에서 실제 SDK 패키지·SDKManifest·WinMD namespace·ARM 파일·EULA를 확인했다. 앱에 통합하기 전 공식 SDK의 초기화 방식과 전체 함수 시그니처, 설치/의존성 배포 조건을 추가 검증해야 한다. activation GUID와 서비스 요청 함수 서명을 코드에 추측해서 넣지 않았다.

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
| 공식 archive의 `HTML media playback sample/JavaScript/media/LadyWashington_MultiLang.mp4` | MP4, H.264 160×96 / AAC 4 tracks, 31.4314초 | 호스트 ffprobe 검사 완료, 사용자 RT에서 영상·음성 출력 PASS |
| SuperSpeedway clear `.ism/Manifest` | H.264 720p, AAC, Smooth Streaming | Smooth SDK 확보 후 비보호 adaptive 비교 |
| SuperSpeedway protected `.ism/Manifest` | H.264 720p/AAC, AES-128 CTR, WRMHEADER 4.0 | T-002 후보, Smooth + PlayReady ARM 경로 필요 |
| Tears of Steel `.mpd` | CENC CTR, DASH, WRMHEADER 4.0 | 640×288 영상의 초기화와 첫 조각 3개를 로컬 보호 영상 진단에 사용 |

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

2026-12-05 사용자 Surface RT의 ARM32 데스크톱 앱에서 비보호 영상과 음성이 재생됐다. 현재 비보호 경로인 MFPlay는 문서상 DRM 보호 콘텐츠를 지원하지 않는다. Microsoft의 Windows 8.1 PlayReady 안내는 Store 앱 SDK를 설명하고 기존 Desktop PC SDK를 사용 중단 대상으로 표시한다. [MFPlay 지원 범위](https://learn.microsoft.com/windows/win32/medfound/getting-started-with-mfplay) · [Windows의 PlayReady 지원](https://learn.microsoft.com/playready/overview/playready-on-windows)

2026-12-05 사용자 기기에서 `MFCreatePMPMediaSession(0, …)`과 세션 종료가 `S_OK`로 완료됐다. 이어 Windows 8.1 데스크톱 Media Engine의 `IsTypeSupported`가 `com.microsoft.playready`와 샘플 MIME 조합을 지원한다고 보고했다. 소스 확인에서 `MFRequireProtectedEnvironment`가 `S_OK`를 반환했다. [Windows 8.1 키 시스템 지원 조회](https://learn.microsoft.com/windows/win32/api/mfmediaengine/nf-mfmediaengine-imfmediaengineclassfactoryex-istypesupported) · [보호 환경 요구 조회](https://learn.microsoft.com/windows/win32/api/mfidl/nf-mfidl-mfrequireprotectedenvironment)

Microsoft가 시험용으로 공개한 `SuperSpeedway_720_230.ismv`를 HTTPS로 받아 크기와 SHA-256을 기록했다. 원본은 단일 파일에 보호된 H.264 224×128 영상과 AAC-LC 음성 트랙을 포함한다. 파일 헤더의 기본 라이선스 호스트는 `playready.directtaps.net`이다. Microsoft 문서는 오래된 기본 주소에 의존하지 않고 시험용 라이선스 URL을 클라이언트에서 지정하는 방법을 안내한다. 공식 서비스 URL의 `GET` 응답은 관찰했으나 라이선스 발급은 시험하지 않았다. 이후 라이선스 검증에는 정상 PlayReady 요청과 응답 처리 경로가 필요하다. [검사한 소스](research/protected-fixture.json) · [Microsoft 시험 콘텐츠](https://learn.microsoft.com/playready/advanced/testcontent/playready-2x-test-content) · [실기기 절차](DESKTOP_PLAYREADY_TEST.md)

첫 라이선스 진단은 PIFF에서 읽은 PlayReady Object를 v0 `pssh`로 감싸 독립 키 세션에 전달했다. 2026-12-06 RT에서 `CreateSession`은 성공했지만 `KeyMessage`, `KeyAdded`, `KeyError` 중 어느 것도 30초 안에 수신하지 못했다. 따라서 실제 HTTPS 라이선스 요청은 발생하지 않았다. 키 세션 입력 형식과 이전 대기 방식 중 어느 것이 영향을 주었는지는 확인되지 않았다. [실기기 기록](CHECKPOINT.md#다음-게이트)

두 번째 빌드에서 보호 Media Engine이 만들어졌으나 소스를 열기 전에 호출한 `SetMediaKeys`가 `MF_INVALID_STATE_ERR`를 반환했다. Microsoft SDK의 `Mferror.h`에서 `0x8070000B` 정의를 확인했다. 구형 IE11 EME 연동 사례인 dash.js 4.7.4도 `loadedmetadata` 또는 `readyState >= 1`을 확인한 뒤 `msSetMediaKeys`를 호출한다. 브라우저 구현 기록은 이 상태 의존성에 대한 참고이며 RT 네이티브 실행 결과는 기기에서 확인한다. [실기기 기록](CHECKPOINT.md#다음-게이트) · [IE11 호환 순서 참고](https://github.com/Dash-Industry-Forum/dash.js/blob/fa13682b83d37cecc7fabeef81919af11e6b2011/src/streaming/protection/models/ProtectionModel_3Feb2014.js#L311-L327)

세 번째 빌드는 `MF_MEDIA_ENGINE_PLAYBACK_HWND` 및 문서에서 요구하는 `MF_MEDIA_ENGINE_CONTENT_PROTECTION_MANAGER`를 보호 모드 구성에 포함한다. 검증된 파일을 먼저 열고 `LOADEDMETADATA`를 기다린 뒤 `SetMediaKeys`를 호출한다. 먼저 발생한 `NeedKey`의 데이터는 보관한다. EME 외의 활성화 요청은 `PMP_ENABLE_CALLBACK`으로 구분한다. `Update` 호출 성공과 `KeyAdded`를 함께 관찰해야 새 라이선스 수락으로 기록한다. [보호 모드 플래그](https://learn.microsoft.com/windows/win32/api/mfmediaengine/ne-mfmediaengine-mf_media_engine_protection_flags) · [보호 관리자 속성](https://learn.microsoft.com/windows/win32/medfound/mf-media-engine-content-protection-manager) · [영상 출력 보호 창](https://learn.microsoft.com/windows/win32/medfound/mf-media-engine-opm-hwnd)

Surface RT에서 `CoWaitForMultipleHandles`에 `COWAIT_DISPATCH_WINDOW_MESSAGES`를 넘긴 시험은 `CO_E_NOT_SUPPORTED`로 끝났다. 네 번째 진단은 `MsgWaitForMultipleObjectsEx`로 STA 메시지 큐와 콜백 이벤트를 함께 처리한다. 메시지 하나를 처리할 때마다 경과 시간과 콜백 도착 여부를 검사하며, 대기 API 오류를 `WIN32_NOTIFY_WAIT`로 기록한다. [Win32 대기 API](https://learn.microsoft.com/windows/win32/api/winuser/nf-winuser-msgwaitformultipleobjectsex)

네 번째 시험에서 엔진은 메모리 바이트 스트림을 설정한 뒤 `MF_E_UNSUPPORTED_BYTESTREAM_TYPE`을 비동기로 반환했다. 다섯 번째 진단은 기기에서 검증한 `MFCreateFile` → `IMFSourceResolver::CreateObjectFromByteStream` 경로로 소스를 만든다. 해시 검증·소스 해석에 동일한 읽기 전용 스트림을 사용한다. `IMFMediaEngineExtension`은 앱 내부 식별자로 요청을 받아 보호 환경이 필요한 소스를 비동기로 전달한다. 새 경로의 메타데이터와 키 연결은 기기에서 확인한다. [소스 리졸버](https://learn.microsoft.com/windows/win32/api/mfidl/nf-mfidl-imfsourceresolver-createobjectfrombytestream) · [Media Engine 소스 확장](https://learn.microsoft.com/windows/win32/api/mfmediaengine/nf-mfmediaengine-imfmediaengineextension-begincreateobject)

다섯 번째 시험에서 `RESOLVED_SOURCE_HANDOFF`가 성공했지만 뒤이어 같은 소스 형식 오류를 받았다. 새 진단은 기본 보호 프로세스로 `MFCreatePMPMediaSession(0, …)`을 열고 검증된 영상 소스와 EVR 출력 노드를 연결한다. 세션의 `BeginEnableContent` 요청을 수신하면 응용 프로그램 스레드에서 `IMFContentEnabler`를 조회하고 취소 상태로 완료한다. DRM 라이선스 및 영상 출력의 실기기 결과는 아직 대기 중이다. [보호 미디어 파일 재생](https://learn.microsoft.com/windows/win32/medfound/how-to-play-protected-media-files) · [재생 토폴로지 구성](https://learn.microsoft.com/windows/win32/medfound/creating-playback-topologies)

직접 PMP 토폴로지로 시험한 SuperSpeedway도 `MESessionTopologySet`에서 `MF_E_UNSUPPORTED_BYTESTREAM_TYPE`을 반환했다. 다음 진단은 Microsoft 테스트 서버의 Tears of Steel 970,010bps 표현을 사용한다. 호스트에서 초기화 조각의 PlayReady `pssh`와 WRMHEADER 4.0, 각 조각의 CENC 암호화 메타데이터와 상대 오프셋을 확인했다. 원본 조각을 수정하지 않고 초기화 조각과 첫 영상 조각 세 개를 연결한 파일은 30,529바이트이며 `ffprobe`가 H.264 640×288과 6.0초를 보고했다. RT에서 다운로드와 보호 토폴로지 해석을 확인한다. [샘플 출처 및 체크섬](research/cenc-fixture.json)

RT에서 CENC 샘플의 다운로드, 검증과 보호 세션 생성은 성공했지만 `MESessionTopologySet`에서 같은 `0xC00D36C4`가 재현됐다. Microsoft 문서상 기본 PMP 세션은 보호 및 비보호 소스를 모두 지원한다. 대조 시험은 사용자 RT에서 앞서 재생된 Lady Washington의 비보호 영상 트랙을 일반 Media Session과 PMP Media Session으로 재생하며 같은 소스 확인과 EVR 토폴로지 생성 코드를 사용한다. [비보호 샘플](research/clear-fixture.json) · [보호 미디어 파일 재생](https://learn.microsoft.com/windows/win32/medfound/how-to-play-protected-media-files)

RT에서 Lady Washington의 일반 세션과 PMP 세션 모두 토폴로지 준비, 세션 시작 및 관찰 완료를 기록했다. 새 빌드는 Win32의 `MF_SESSION_REMOTE_SOURCE_MODE`, `MFGetService`, `IMFPMPHost::CreateObjectByCLSID`와 `IMFSourceResolver::BeginCreateObjectFromURL`로 동일한 CENC 샘플의 소스를 보호 프로세스 안에서 생성한다. 리졸버와 미디어 소스의 스레드 간 COM 전달에는 표준 마샬링을 사용한다. `IMFPMPHost` 메서드 순서는 공식 SDK 헤더와 대조했다. `MF_PMP_SERVICE`, 원격 소스 속성과 인터페이스 IID는 Microsoft Windows SDK CPP x64 10.0.26100.3916의 `mfuuid.lib`에서 확인했다. 이 라이브러리의 SHA-256은 `db94ff0fbfb5dcc2f3d4c1914b66ef5301065cb26c5e81306d12c0f5fef230f5`이며 배포물에는 포함하지 않는다. [Microsoft PMP Media Session](https://learn.microsoft.com/windows/win32/medfound/pmp-media-session) · [SDK 패키지](https://www.nuget.org/packages/Microsoft.Windows.SDK.CPP.x64/10.0.26100.3916)

실기기에서 보호 프로세스 안의 CENC 영상 소스 해석과 프록시 전달은 성공했다. `MESessionTopologySet`은 `E_UNEXPECTED`를 반환했다. 이 상태 코드만으로 어느 구성 요소에서 실패했는지 확정할 수 없다. 기본 출력 대조 시험은 원격 비보호 영상을 EVR로 연결하고, 별도 세션에서 같은 Tears of Steel 콘텐츠의 보호 AAC를 Streaming Audio Renderer로 연결한다. 두 원격 리졸버 요청은 콜백과 마샬링 상태를 각각 소유한다. [AAC 샘플 출처 및 체크섬](research/cenc-audio-fixture.json) · [오디오 렌더러 활성화 API](https://learn.microsoft.com/windows/win32/api/mfidl/nf-mfidl-mfcreateaudiorendereractivate)

원격 소스 대조 시험에서 비보호 영상과 보호 AAC 모두 파일을 열고 렌더러를 연결했지만 `MESessionTopologySet`에서 같은 `0x8000FFFF`를 받았다. 다음 실기기 진단은 키 세션 요청과 재생 토폴로지 문제를 따로 확인한다. 공식 CENC 초기화 조각의 해시를 검증한 뒤 원본 PlayReady `pssh`를 `IMFMediaKeys::CreateSession`에 전달하고 기존 STA 메시지 대기로 콜백을 받는다. 초기화 조각은 1,894바이트이며 원본 `pssh`는 오프셋 1,002부터 892바이트다. 첫 독립 키 세션 시험은 SuperSpeedway의 PlayReady Object를 새 `pssh`로 감싸고 MTA에서 커널 이벤트만 기다렸다. 새 진단의 요청·수락 이벤트는 실기기 시험 대기 중이다. [공식 CENC 샘플](research/cenc-fixture.json) · [Windows 8.1 키 세션 API](https://learn.microsoft.com/windows/win32/api/mfmediaengine/nf-mfmediaengine-imfmediakeys-createsession)

RT에서 공식 원본 CENC 초기화 데이터로도 `CREATE_KEY_SESSION`은 성공했고 `WAIT_LICENSE_CHALLENGE`는 `0x800705B4`로 끝났다. 새 진단은 Windows 8.1의 `IMFMediaEngineClassFactoryEx::CreateMediaSourceExtension`으로 Media Engine의 소스를 만들고 `IMFSourceBuffer::Append`로 SHA-256을 검증한 공식 영상 조각들을 입력한다. 앱은 조각마다 `OnUpdateEnd`를 기다리며 이미 받은 `NeedKey` 데이터는 보존한다. 이후 메타데이터 준비 상태를 확인하고 모듈을 엔진에 연결한다. 재생 성공과 라이선스 수락은 실기기로 확인한다. [Windows 8.1 MSE 생성 API](https://learn.microsoft.com/windows/win32/api/mfmediaengine/nf-mfmediaengine-imfmediaengineclassfactoryex-createmediasourceextension) · [소스 버퍼 Append API](https://learn.microsoft.com/windows/win32/api/mfmediaengine/nf-mfmediaengine-imfsourcebuffer-append)

RT에서 같은 영상 조각과 라이선스 설정으로 `MF_MEDIA_ENGINE_ENABLE_PROTECTED_CONTENT`(`0x01`)과 `MF_MEDIA_ENGINE_USE_PMP_FOR_ALL_CONTENT`를 추가한 조합(`0x03`)을 비교했다. 두 설정 모두 스트리밍 소스 열기와 초기화 조각 제출 뒤 `MF_E_TOPOLOGY_VERIFICATION_FAILED`(`0xC00D715B`)를 보고했고 `NeedKey`는 관찰되지 않았다. Microsoft 문서에 따르면 PMP는 참여하는 구성 요소의 신뢰와 출력 조건을 검사한다. 이 HRESULT로는 실패한 구성 요소나 검증 조건을 특정할 수 없다. [보호 미디어 경로의 신뢰 모델](https://learn.microsoft.com/windows/win32/medfound/protected-media-path) · [Media Engine 보호 미디어 경로 옵션](https://learn.microsoft.com/windows/win32/api/mfmediaengine/ne-mfmediaengine-mf_media_engine_protection_flags)

## Venetium과 Chromium 150의 PlayReady 경로

Venetium의 독립 체크아웃에서 공개 패치와 ARM32 빌드 설정을 검토했다. Venetium의 GPLv3는 프로젝트 자체 패치와 도구에 적용된다. 공개 패치에서 Windows RT 8.1용 PlayReady 모듈 연결이나 아래 Chromium 플랫폼 검사를 대체하는 코드는 확인되지 않았다. 실기기 Venetium에서 받은 결과는 PlayReady 키 시스템 또는 요청한 구성에 대한 접근 거절이다. [Venetium 소스 `121569d`](https://github.com/hamed7ir/venetium/tree/121569d6471d55556488173433772d2ae77797e5) · [브라우저 실기기 결과](DESKTOP_LICENSE_TEST.md#브라우저-비교-결과)

Chromium `150.0.7871.256`의 `enable-hardware-secure-decryption`은 기능 플래그를 바꾼다. Media Foundation 보호 재생 함수는 x86-64 빌드에서 Windows 10 2004 이상과 해당 기능 플래그를 모두 요구하며 ARM32에서는 `false`를 반환한다. 이 Chromium 경로가 사용하는 `IMFContentDecryptionModule`도 Windows 10 2004부터 지원된다. Windows RT 8.1에서 별도 포트를 시도하려면 `IMFMediaKeys` 등 RT에서 지원되는 API를 통해 공식 라이선스 수락 및 보호 재생을 먼저 입증해야 한다. [Chromium 플래그](https://github.com/chromium/chromium/blob/150.0.7871.256/chrome/browser/about_flags.cc#L5170-L5177) · [Chromium 플랫폼 검사](https://github.com/chromium/chromium/blob/150.0.7871.256/media/base/win/mf_feature_checks.cc#L24-L40) · [Windows CDM API](https://learn.microsoft.com/windows/win32/api/mfcontentdecryptionmodule/nn-mfcontentdecryptionmodule-imfcontentdecryptionmodule) · [Windows 8.1 MediaKeys API](https://learn.microsoft.com/windows/win32/api/mfmediaengine/nn-mfmediaengine-imfmediakeys)
