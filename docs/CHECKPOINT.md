# 데스크톱 전환 체크포인트

**2026-12-05 KST: 사용자가 ARM32 Windows desktop EXE를 필수로 지정해 작업을 재개했다. APPX 경로는 중단했다.** 12/04의 중단 요청과 Store 재실행 계획은 최신 지시로 대체된다. 당시 기록은 `docs/reports/2026-12-04-paused-checkpoint.md`에 보존한다.

## 현재 구현

- `samples/DesktopProbe/main.c`: freestanding C/Win32, ARM32 desktop 창과 시스템 미디어 DLL/export 관찰. 실제 재생·DRM·Netflix는 미구현.
- Linux Cloud에서 고정 LLVM/MinGW로 실제 EXE 생성 성공. 첫 검증된 파일 6,656 bytes, SHA-256 `f0213ebade1f6b10f10adfe6390613603fae983bd857465baeafbaabc7b33b16`.
- ARMNT/PE32/Thumb-2, GUI, OS/subsystem 6.3, AppContainer 없음, ARM unwind, ASLR/NX, manifest, 세 system DLL의 허용 API만 확인. .NET/CRT/APPX 의존성 없음. 미서명 native EXE.
- 잘못된 target 거부 테스트 6개 PASS. RT 실행 결과는 아래 실기기 기록을 참조한다.
- `scripts/install-desktop-tools.py`, `build-desktop.py`, `inspect-desktop-pe.py`, `desktop-imports.json`, `desktop-toolchain.json`으로 재현한다.
- Compiler archive의 GitHub 제공 SHA-256 일치 확인. 현재 Cloud 도구는 `/workspace/.tools/llvm-mingw-20261202-ucrt-ubuntu-22.04-x86_64`.
- 빌드: `NETFLIXRT_LLVM_ROOT=/workspace/.tools/llvm-mingw-20261202-ucrt-ubuntu-22.04-x86_64 python3 scripts/build-desktop.py`.
- 결과 ZIP: `artifacts/desktop-probe/NetflixRT-DesktopProbe-ARM32.zip`. README/보고/체크섬/고지를 함께 전달한다.
- `desktop-probe.yml`은 수동 Linux CI. 기존 Windows Store 워크플로 3개는 `archive/store-ci/*.disabled`로 이동했으며 재실행하지 않는다.

## 완료한 Linux CI 검증

- run **47459224008** 성공: https://github.com/che5ya/netflix-rt/actions/runs/47459224008
- 소스 `6e5907782c2813cbad622c1bd39e8b0fa052bf4b`, clean checkout. 2026-12-05 10:07:25~10:07:45 KST, job 20초. 도구 fresh 다운로드/해시/추출 11초, 앱 build 및 검증·6개 테스트·업로드 모두 성공.
- Cloud local EXE와 CI EXE의 SHA-256 `f0213ebade1f6b10f10adfe6390613603fae983bd857465baeafbaabc7b33b16` 일치. 코드/리소스가 같은 빌드의 byte 재현성을 확인했다.
- GitHub artifact **15905722199**, `NetflixRT-DesktopProbe-ARM32-47459224008`, ZIP 9,945 bytes, 7일 보관. local ZIP은 다른 ZIP 메타데이터/보고 형식 때문에 9,795 bytes이며 내부 EXE checksum은 동일하다.
- `docs/research/desktop-build-ci.json`에 API/Check annotation 증거를 저장했다. `llvm-readobj`로도 ARMNT, 32bit, OS/subsystem 6.3, GUI, ARM exception table, CLR 없음, 세 system DLL을 별도로 읽었다.
- 실행 중인 Store 빌드는 시작하지 않았다. Windows/VS 설치 재시도는 필요 없다.

## Surface RT 실기기 확인 (2026-12-05 KST)

사용자 제공 사진에서 `NetflixRT · ARM32 Desktop Probe` 창과 미디어 구성요소 결과 창을 확인했다. 탐색기의 폴더 이름에는 CI 실행 번호 `47459224008`이 표시된다. `RT_DESKTOP_LAUNCH_VERIFIED`는 사용자 기기에서 창 열기와 진단 버튼 동작 기준 PASS다. 종료 동작은 미확인이다.

| System32 DLL | 소스에서 조회하는 함수 | 사진에 표시된 결과 |
|---|---|---|
| `mfplat.dll` | `MFStartup` | `LOAD_OK; EXPORT_FOUND` |
| `mf.dll` | `MFCreateMediaSession` | `LOAD_OK; EXPORT_FOUND` |
| `evr.dll` | `DllGetClassObject` | `LOAD_OK; EXPORT_FOUND` |
| `mfplay.dll` | `MFPCreateMediaPlayer` | `LOAD_OK; EXPORT_FOUND` |

이 빌드는 `LoadLibraryExW`로 DLL을 로드하고 `GetProcAddress`로 함수 주소를 조회했다. 함수 호출, 영상·음성 출력, DRM, Netflix 재생은 미검증이다.

## 다음 게이트

사용자 Surface RT에서 ARM32 데스크톱 실행과 비보호 MP4의 영상·음성 재생을 확인했다. 현재 데스크톱 보호 재생 경로는 공식 PlayReady 샘플의 보호 경로 검증에서 멈췄다. 라이선스 수락 및 보호 재생은 확인되지 않아 Netflix 단계는 보류한다. [로드맵](ROADMAP.md)

1. Linux cross-build/검사/업로드 게이트는 완료했다. 새 코드 변경이 없으면 같은 검사를 반복할 필요가 없다.
2. 사용자의 Windows RT 8.1 기기에서 EXE 창과 구성요소 진단을 확인했다. 종료 동작은 다음 기기 시험에서 함께 확인할 수 있다.
3. **2026-12-05 KST, 비보호 재생 PASS.** 사용자가 `NetflixRT.DesktopMedia.exe`에서 공식 샘플 영상이 잘 재생되고 음성이 들린다고 보고했다. 원본에는 `eng`(기본), `hin`, `zho`, `pol` AAC 트랙이 있다. 사용자는 중국어처럼 들렸다고 보고했으며 선택된 트랙, 일시정지·재개·중지·종료 동작은 미확인이다. [재생 시험 안내](DESKTOP_MEDIA_TEST.md)
4. **2026-12-05 KST, 보호 미디어 세션 PASS.** 사용자 사진에 `COM_INIT`, `MF_STARTUP`, `PMP_CREATE`, `PMP_SHUTDOWN`, `MF_SHUTDOWN` 모두 `0x00000000`과 `PMP_SESSION: PASS`가 표시된다. 진단은 `MFCreatePMPMediaSession(0, …)`로 기본 보호 프로세스의 세션을 요청했다. [보호 미디어 세션 시험](DESKTOP_PMP_TEST.md)
5. **2026-12-05 KST, PlayReady 호환성 PASS.** 사용자 사진에서 `MEDIA_ENGINE_FACTORY_EX`, `PLAYREADY_IS_TYPE_SUPPORTED`, `RESOLVE_MEDIA_SOURCE` 및 `REQUIRE_PROTECTED_ENVIRONMENT`가 각각 `0x00000000`으로 표시됐다. `PLAYREADY_TYPE: YES`, `SOURCE_PROTECTION: REQUIRED`, 소스와 Media Foundation 종료 결과도 확인했다. [PlayReady 호환성 시험](DESKTOP_PLAYREADY_TEST.md)
6. **2026-12-06 KST, 첫 테스트 라이선스 진단은 요청 생성 대기에서 시간 초과.** 사용자 사진에서 `VERIFY_MICROSOFT_FIXTURE`, `CREATE_MEDIA_KEYS`, `CREATE_KEY_SESSION`은 모두 `0x00000000`, `WAIT_LICENSE_CHALLENGE`는 `0x800705B4`로 확인했다. 앱의 공식 라이선스 HTTPS 요청 전 중단됐고 세션·키 객체·Media Foundation 종료는 성공했다.
7. **2026-12-06 KST, 두 번째 시험은 키 객체 연결 단계에서 중단.** 사용자 제공 텍스트에서 `CREATE_MEDIA_KEYS`와 `CREATE_PROTECTED_ENGINE`은 `S_OK`, `SET_MEDIA_KEYS`는 `0x8070000B`(`MF_INVALID_STATE_ERR`)였다. 소스 로드와 HTTPS 라이선스 요청 전 중단됐다. 종료 API는 모두 성공했다. [Microsoft SDK 오류 정의](https://github.com/microsoft/win32metadata/blob/d31cac6680cadbaf39045301128048baccec92d2/generation/WinSDK/RecompiledIdlHeaders/um/Mferror.h)
8. 세 번째 시험은 창 렌더링 모드와 콘텐츠 보호 관리자를 설정해 검증된 로컬 소스를 먼저 열고 `LOADEDMETADATA`와 준비 상태 `HAVE_METADATA`를 확인한 뒤 `SetMediaKeys`를 호출한다. 먼저 도착한 `NeedKey` 데이터는 보관한다. `WAIT_LOADED_METADATA`, `SET_MEDIA_KEYS`, `WAIT_ENGINE_NEED_KEY`, `WAIT_LICENSE_CHALLENGE`를 각각 관찰한다. [라이선스 시험 안내](DESKTOP_LICENSE_TEST.md)
9. **2026-12-06 KST, 세 번째 시험에서 보호 소스 설정 성공 후 COM 대기 오류.** `SET_PROTECTED_SOURCE`는 `S_OK`, `WAIT_LOADED_METADATA`는 `0x80004021`(`CO_E_NOT_SUPPORTED`)이었다. 코드는 `CoWaitForMultipleHandles`의 오류를 이 단계에 기록하므로 메타데이터 로드 결과와 키 연결은 확인하지 못했다. 다음 빌드는 콜백 이벤트와 Win32 메시지 큐를 함께 기다리고 대기 API 오류를 `WIN32_NOTIFY_WAIT`로 구분한다. [Microsoft SDK 오류 정의](https://github.com/microsoft/win32metadata/blob/d31cac6680cadbaf39045301128048baccec92d2/generation/WinSDK/RecompiledIdlHeaders/shared/winerror.h#L31115-L31121) · [Win32 대기 API](https://learn.microsoft.com/windows/win32/api/winuser/nf-winuser-msgwaitformultipleobjectsex)
10. **2026-12-06 KST, 네 번째 시험에서 엔진의 비동기 소스 오류를 수신.** `SET_PROTECTED_SOURCE`는 `S_OK`, `MEDIA_ENGINE_ERROR`는 `0x4`(`SRC_NOT_SUPPORTED`), 확장 오류는 `0xC00D36C4`(`MF_E_UNSUPPORTED_BYTESTREAM_TYPE`)였다. 새 빌드는 기존 호환성 진단처럼 로컬 파일을 `MFCreateFile`로 열고, SHA-256을 검증한 같은 바이트 스트림을 `video/mp4` 힌트로 해석한다. 보호 환경 요구를 확인한 `IMFMediaSource`를 Media Engine 확장 콜백에 전달한다. [Microsoft SDK 오류 정의](https://github.com/microsoft/win32metadata/blob/d31cac6680cadbaf39045301128048baccec92d2/generation/WinSDK/RecompiledIdlHeaders/um/Mferror.h#L303-L309) · [Media Engine 소스 확장](https://learn.microsoft.com/windows/win32/api/mfmediaengine/nf-mfmediaengine-imfmediaengineextension-begincreateobject)
11. **2026-12-06 KST, 다섯 번째 시험에서 보호 소스 전달 성공 후 같은 Media Engine 오류.** `RESOLVE_MEDIA_SOURCE`, `REQUIRE_PROTECTED_ENVIRONMENT`, `RESOLVED_SOURCE_HANDOFF`는 모두 `S_OK`였다. 이후 Media Engine은 `0x4`와 `0xC00D36C4`를 보고했다. 다음 시험은 소스의 보호 영상 트랙과 EVR을 토폴로지로 구성해 Windows 기본 보호 프로세스에 제출한다. 콘텐츠 활성화가 요청되면 지원 여부를 조회하고 취소 결과를 콜백으로 전달한다. [보호 영상 세션 시험 안내](DESKTOP_PMP_TOPOLOGY_TEST.md)
12. **2026-12-06 KST, 보호 세션도 기존 샘플을 토폴로지 해석에서 거절.** `VIDEO_REQUIRES_PMP`, `PMP_CREATE`, `PMP_SET_TOPOLOGY`는 성공했다. 세션의 후속 이벤트 `MESessionTopologySet`(`0x65`)에는 `0xC00D36C4`가 기록됐다. 토폴로지 준비 및 콘텐츠 활성화 요청은 관찰되지 않았다. 다음 시험에는 Microsoft PlayReady 2.0+ 컬렉션의 Tears of Steel H.264 CENC 640×288 영상 6초 분량을 사용한다. [샘플 출처 및 체크섬](research/cenc-fixture.json)
13. **2026-12-06 KST, Tears of Steel CENC도 같은 보호 토폴로지 오류.** RT에서 `DOWNLOAD_MICROSOFT_CENC`, `FIXTURE_TEARS_OF_STEEL_CENC`, `PMP_CREATE`, `PMP_SET_TOPOLOGY`는 성공했다. `MESessionTopologySet`에서 다시 `MF_E_UNSUPPORTED_BYTESTREAM_TYPE`이 발생했다. 두 보호 샘플 모두 콘텐츠 활성화 요청 전 단계에서 종료됐다. 다음 빌드는 사용자 기기에서 앞서 재생된 Lady Washington 비보호 MP4를 일반 세션과 기본 PMP 세션에 연결하고 영상 트랙, EVR 및 토폴로지 설정을 동일하게 유지한다. [대조 시험 안내](DESKTOP_PMP_TOPOLOGY_TEST.md)
14. **2026-12-06 KST, Lady Washington 비보호 대조 시험에서 두 세션 모두 시작.** `CLEAR_STANDARD_SESSION`과 `CLEAR_PMP_SESSION`에서 `SESSION_TOPOLOGY_SET`, `SESSION_TOPOLOGY_READY`, `SESSION_STARTED`, `SESSION_OBSERVATION_COMPLETED`가 모두 `S_OK`였다. 첨부 로그에 화면 관찰 결과는 없었다. 보호 샘플에서는 아직 콘텐츠 활성화 요청을 받지 못했다. 다음 시험은 `MF_SESSION_REMOTE_SOURCE_MODE`로 보호 프로세스 안에 Microsoft 소스 리졸버를 만들고 같은 CENC MP4를 비동기로 연다. [PMP Media Session](https://learn.microsoft.com/windows/win32/medfound/pmp-media-session)
15. **2026-12-06 KST, 보호 프로세스 안에서 CENC 영상 해석 성공 후 토폴로지 오류.** `GET_PMP_HOST`, `CREATE_PMP_RESOLVER`, `REMOTE_RESOLVE_MEDIA_SOURCE`, `UNMARSHAL_PMP_SOURCE`, `VIDEO_REQUIRES_PMP`와 `SESSION_SUBMIT_TOPOLOGY`가 `S_OK`였다. 후속 `MESessionTopologySet`(`0x65`)에서 `E_UNEXPECTED`(`0x8000FFFF`)가 발생했다. 새 시험은 같은 보호 프로세스 소스 방식으로 비보호 Lady Washington과 보호 Tears of Steel AAC를 개별 세션에서 검사한다. [출력 대조 시험](DESKTOP_PMP_TOPOLOGY_TEST.md)
16. **2026-12-06 KST, 보호 프로세스 내부 소스 시험에서 비보호 영상과 보호 AAC가 같은 오류.** `REMOTE_PMP_CLEAR_VIDEO` 및 `REMOTE_PMP_CENC_AUDIO`는 다운로드와 해시 검증, `REMOTE_RESOLVE_MEDIA_SOURCE`, `UNMARSHAL_PMP_SOURCE`, 해당 렌더러 생성과 토폴로지 제출에 성공했다. 두 세션 모두 후속 `MESessionTopologySet`이 `0x8000FFFF`를 보고했다. 토폴로지 준비, 세션 시작 및 콘텐츠 활성화 요청은 두 로그 구간에 기록되지 않았다. 이 결과는 시험한 원격 소스 경로의 실패가 보호 영상이나 EVR에만 국한되지 않음을 보여 준다. 다음 진단은 공식 Tears of Steel의 원본 CENC 초기화 데이터로 키 세션을 직접 열고 STA 메시지 루프에서 요청을 기다린다. [테스트 라이선스 시험](DESKTOP_LICENSE_TEST.md)
17. **2026-12-06 KST, CENC 원본 초기화 데이터로 키 세션 생성 후 요청 대기 시간 초과.** `DOWNLOAD_VERIFIED_CENC_INIT`, `CREATE_MEDIA_KEYS`, `CREATE_KEY_SESSION`은 `S_OK`였다. `WAIT_LICENSE_CHALLENGE`에서 `0x800705B4`를 받았다. Microsoft 테스트 서버로 라이선스 POST를 보내기 전 단계다. 새 진단은 Windows 8.1의 Media Source Extensions에 같은 샘플의 초기화 조각과 영상 조각 3개를 추가하고, 스트리밍 버퍼와 `NeedKey` 콜백을 구분하여 기록한다. [CENC 스트리밍 시험](DESKTOP_LICENSE_TEST.md)
18. **2026-12-06 KST, CENC 스트리밍 초기화 중 보호 경로 검증 오류.** `CREATE_MSE_SOURCE`, `MSE_WAIT_SOURCE_OPEN`, `MSE_ADD_VIDEO_BUFFER`, `MSE_APPEND_INITIALIZATION`은 `S_OK`였다. 초기화 조각 제출 뒤 첫 `OnUpdateEnd`를 기다리는 도중 `MEDIA_ENGINE_ERROR 0x00000004`와 `MEDIA_ENGINE_HRESULT 0xC00D715B`가 기록됐다. SDK는 오류를 `MF_E_TOPOLOGY_VERIFICATION_FAILED`로 정의한다. `MSE_NEED_KEY_OBSERVED 0x00000001`은 키 콜백을 받지 않았음을 뜻한다. 새 빌드는 같은 조각을 사용하고 엔진 생성 플래그에 문서화된 `MF_MEDIA_ENGINE_USE_PMP_FOR_ALL_CONTENT`를 추가한다. [SDK 오류 정의](https://github.com/microsoft/win32metadata/blob/d31cac6680cadbaf39045301128048baccec92d2/generation/WinSDK/RecompiledIdlHeaders/um/Mferror.h#L2572-L2578) · [Microsoft 보호 옵션](https://learn.microsoft.com/windows/win32/api/mfmediaengine/ne-mfmediaengine-mf_media_engine_protection_flags)
19. **2026-12-06 KST, 엔진 생성 시 PMP를 지정해도 같은 보호 경로 오류.** 같은 Microsoft CENC 조각으로 기본 `0x01`과 PMP를 추가한 `0x03` 설정을 비교했다. 새 실기기 로그에서 `MEDIA_ENGINE_PROTECTION_FLAGS 0x00000003`, 엔진 생성, 소스 연결, 스트리밍 버퍼 생성과 초기화 조각 제출 성공을 확인했다. 조각 처리 중 다시 `MF_E_TOPOLOGY_VERIFICATION_FAILED`(`0xC00D715B`)가 발생했다. `MSE_NEED_KEY_OBSERVED 0x00000001`로 키 요청 콜백을 받지 못했고 앱의 라이선스 요청 단계에 도달하지 못했다. 실패한 구성 요소는 이 오류만으로 특정할 수 없다. [비교 시험 안내](DESKTOP_LICENSE_TEST.md)
20. **2026-12-06 KST, 실기기의 미디어 추적 공급자 확인.** Surface RT `6.3.9600`의 `logman query providers` 출력에서 `Microsoft-Windows-MediaFoundation-Platform`과 `Microsoft-Windows-MediaFoundation-PlayAPI`를 확인했다. 공급자 등록은 확인했으며 추적 수집과 이벤트 확인은 대기 중이다. [실기기 오류 추적 절차](DESKTOP_LICENSE_TEST.md#실기기-오류-추적)
21. **2026-12-06 KST, 추적 세션은 시작·종료됐고 PowerShell에서 이벤트를 읽지 못했다.** 사용자의 ARM32 PowerShell 7.1.7 화면에서 `logman` 시작·종료 성공과 `Get-WinEvent`의 `NoMatchingEventsFound`를 확인했다. 첨부 앱 로그에는 보호 플래그 `0x00000003`, `MF_E_TOPOLOGY_VERIFICATION_FAILED`(`0xC00D715B`), `MSE_NEED_KEY_OBSERVED 0x00000001`이 다시 기록됐다. 저장된 ETL의 `tracerpt` 확인은 대기 중이다. [기존 ETL 확인 절차](DESKTOP_LICENSE_TEST.md#기존-etl-다시-읽기)
22. **2026-12-06 KST, Windows `tracerpt`로 ETL 재확인.** 변환은 성공했고 `TRACERPT_RECORDS 1`, `NO_MEDIA_EVENTS`가 표시됐다. XML에서 레코드 하나를 읽었고 그중 `Platform` 또는 `PlayAPI`로 집계된 이벤트는 없었다. XML 원문을 확인하지 않았으므로 레코드의 종류는 미확인이다. 이 추적으로 보호 경로에서 실패한 구성 요소를 특정할 수 없었다. [기존 ETL 확인 절차](DESKTOP_LICENSE_TEST.md#기존-etl-다시-읽기)
23. **2026-12-06 KST, 세 브라우저에서 PlayReady 비교 시험.** 사용자 화면에서 DASH-IF 2.9.3, 동일한 Microsoft MPD와 `com.microsoft.playready` 선택을 확인했다. IE11은 `MEDIA_ERR_SRC_NOT_SUPPORTED (0x800C2EE7)`, Varan은 Dash.js 24 이후 `MEDIA_ERR_DECODE (0x806E0005: EME not supported)`, Venetium은 Dash.js 112로 종료됐다. 세 결과 모두 재생 시간이 `00:00`이었다. 브라우저 보호 재생 성공은 미확인이다. [오류별 분석](DESKTOP_LICENSE_TEST.md#브라우저-비교-결과)
24. **2026-12-06 KST, IE11 PlayReady 키 시스템 접근과 미디어 다운로드 확인.** F12 콘솔에서 MPD 파싱, `KeySystem Access Granted (com.microsoft.playready)`, 영상·음성 초기화 조각과 미디어 조각 로드 완료, `loadedmetadata`가 확인됐다. 이후 `MEDIA_ERR_SRC_NOT_SUPPORTED (0x800C2EE7)`와 소스 버퍼 제거 실패가 이 순서로 나왔다. 라이선스 HTTP 요청과 응답은 콘솔 화면만으로 확인할 수 없다. [IE11 콘솔 확인 결과](DESKTOP_LICENSE_TEST.md#ie11-콘솔-확인-결과)
25. **2026-12-06 KST, IE11 F12에서 라이선스 POST 미관찰.** 네트워크 기록 12개는 모두 HTTPS `GET`과 HTTP `200`이었다. MPD, 영상·음성 초기화 조각, 미디어 조각 요청이 포함됐다. `rightsmanager.asmx` 요청은 표시되지 않았다. 관찰 범위는 IE11 F12에 표시된 DASH-IF 요청이며 PlayReady 내부 통신 여부는 미확인이다. [IE11 네트워크 확인 결과](DESKTOP_LICENSE_TEST.md#ie11-네트워크-확인-결과)
26. **2026-12-06 KST, IE11 키 세션 생성과 `NeedKey` 확인.** DEBUG 화면에 `DRM: Session created.`와 `DRM: onNeedKey`가 표시됐다. 영상 버퍼가 10초까지 쌓였으나 `currentTime`은 `0`이었고 `0x800C2EE7`이 재현됐다. 공유된 화면에서 `onKeyMessage`와 `Key added`는 확인되지 않았다. 이전 F12 네트워크 기록에서도 라이선스 POST가 표시되지 않았다. 사용자는 Venetium의 재현 절차와 오류를 공개 Issue에 등록했다. [IE11 키 이벤트 결과](DESKTOP_LICENSE_TEST.md#키-세션과-라이선스-이벤트-확인) · [Venetium Issue #10](https://github.com/hamed7ir/venetium/issues/10)
27. **2026-12-06 KST, IE11 시험 시각의 시스템 DNS 시간 초과 이벤트 0건.** 사용자 Surface RT의 관리자 권한 PowerShell 7.1.7에서 `DNS_TIMEOUTS 0`을 확인했다. 조회 범위는 11:53:44 KST 전후 2분에 기록된 시스템 이벤트 `1014`다. 실패한 DNS 호스트나 `0x800C2EE7`의 원인은 특정되지 않았다. [DNS 조회 결과](DESKTOP_LICENSE_TEST.md#기존-windows-dns-기록-확인)

재생 진단 CI는 소스 `12b7617f1a3bcb1f66f6db99e5dab3c71e12e356`에서 ARM32 빌드·PE 검사·대상 검사 6개·아티팩트 업로드를 완료했다. Cloud와 CI EXE의 SHA-256은 `0548f86cd9ef664af64efc7bcd7869ad7a80c55fb900d60182deeb903e591dde`로 일치했다. 사용자 보고로 `RT_MEDIA_VERIFIED`를 영상·음성 출력 기준 PASS로 기록했다. [CI 실행 기록](https://github.com/che5ya/netflix-rt/actions/runs/47497635819) · [재생 진단 ZIP](https://github.com/che5ya/netflix-rt/actions/runs/47497635819/artifacts/15922403983)

보호 미디어 세션 진단 CI는 소스 `c714d0e27f0387235e6822bf513123c7e4ef1c2d`에서 ARM32 빌드와 대상 검사 6개를 통과했다. Cloud와 CI의 EXE SHA-256은 `1dba0d7a0eea847fad1f7d3f010530c7938487ba512cd309066f385f40b8e6e8`로 일치했다. 사진 속 탐색기 폴더에 해당 CI 실행 번호가 표시된다. [CI 실행 기록](https://github.com/che5ya/netflix-rt/actions/runs/47519602892) · [보호 미디어 세션 진단 ZIP](https://github.com/che5ya/netflix-rt/actions/runs/47519602892/artifacts/15931709777)

PlayReady 호환성 진단 CI는 소스 `089ffc2db9d4f1df3438aacdd8d35a172e86d0cc`에서 ARM32 빌드와 대상 검사 6개를 통과했다. Cloud와 CI의 EXE SHA-256은 `69723c1e9c2b7fb6c774bd2805be16ba609537ddfe703f9fee8b86cd7eb521bf`로 일치했다. 사용자 기기에서 위의 호환성 결과를 확인했다. [CI 실행 기록](https://github.com/che5ya/netflix-rt/actions/runs/47526895138) · [PlayReady 호환성 진단 ZIP](https://github.com/che5ya/netflix-rt/actions/runs/47526895138/artifacts/15936035417)

첫 테스트 라이선스 진단 CI는 소스 `6b4ac8c4d0b8ae0b455a4445ec5e010f634585f8`에서 요청 형식 검사, ARM32 빌드 및 대상 검사 6개를 통과했다. Cloud와 CI EXE의 SHA-256은 `15d880f03f9a9e54cb5ed918fd124cb7e7ca44447eb96c6c117757ca809470fb`로 일치했다. 이 실행 파일에서 위 시간 초과를 관찰했다. [첫 CI 실행 기록](https://github.com/che5ya/netflix-rt/actions/runs/47530569863)

두 번째 빌드 CI는 소스 `19be5d559cb529b519dfdcacc3751823dd11e74d`에서 성공했다. Cloud 및 CI EXE의 SHA-256은 `ece851f433546142d8c175a0dcd870b3e0b4aa6075c620f8dc072a0d9c6f9a5b`로 일치했다. 이 빌드에서 `SET_MEDIA_KEYS` 오류를 관찰했다. [CI 실행 기록](https://github.com/che5ya/netflix-rt/actions/runs/47536219101)

세 번째 테스트 라이선스 진단 CI는 소스 `2089b2abcf0316602f3536c92b665522bbac8d04`에서 ARM32 빌드, 대상 검사 6개와 ZIP 업로드를 완료했다. Cloud 및 CI EXE의 SHA-256은 `fc567a96acecd17a996ef63a3cf7c3f2cc0150a3479ff1ccafc8d689634135e2`로 일치했다. 이 빌드에서 `CoWaitForMultipleHandles` 오류를 관찰했다. [CI 실행 기록](https://github.com/che5ya/netflix-rt/actions/runs/47537781674)

네 번째 테스트 라이선스 진단 CI는 소스 `4a33352d0ff5f45078b36d5765d252e4385e317b`에서 ARM32 빌드, 대상 검사 6개와 ZIP 업로드를 완료했다. Cloud 및 CI EXE의 SHA-256은 `e0b1fcca2747d743c9215f134d449bd9cdc3c2075e87dffe02c2f244b607673b`로 일치했다. Cloud에서 `bash scripts/test-host.sh` 14개도 통과했다. 이 빌드에서 Media Engine의 스트림 형식 오류 콜백을 수신했다. [CI 실행 기록](https://github.com/che5ya/netflix-rt/actions/runs/47538700419)

다섯 번째 테스트 라이선스 진단 CI는 소스 `9768e594736f339f8115fedccdfcb41859a906b6`에서 ARM32 빌드, 대상 검사 6개와 ZIP 업로드를 완료했다. Cloud와 CI EXE의 SHA-256은 `e89a6e6e8298ac56ab5e7c892279f815e0afc72839f0788b0d5b54f197ce0a67`로 일치했다. `bash scripts/test-host.sh`는 14개 통과했다. 사용자 기기에서 `RESOLVED_SOURCE_HANDOFF` 성공과 후속 Media Engine 오류를 관찰했다. [CI 실행 기록](https://github.com/che5ya/netflix-rt/actions/runs/47540957481) · [테스트 라이선스 진단 ZIP](https://github.com/che5ya/netflix-rt/actions/runs/47540957481/artifacts/15941323198)

첫 보호 영상 세션 진단 CI는 소스 `471639910b8cfa7879499c1f79a0bbdd538f376d`에서 ARM32 빌드와 대상 검사 6개, ZIP 업로드를 완료했다. Cloud와 CI EXE의 SHA-256은 `38c8d16858d70e72f3ec778f03b5dae54013525a2916e6cc18eb4ce62452bc98`로 일치했다. `bash scripts/test-host.sh` 14개 통과. 이 빌드로 실기기에서 토폴로지 해석 오류를 관찰했다. [CI 실행 기록](https://github.com/che5ya/netflix-rt/actions/runs/47543843002)

PMP CENC CI는 소스 `e9f0f8d713179d648a1b129694825ea85c04bc13`에서 ARM32 빌드, 대상 검사 6개와 ZIP 업로드를 완료했다. Cloud와 CI EXE의 SHA-256은 `d5c21c060fdf66d738df01f61840cffa7b7988350d2c8edac3412bd13bc1016f`로 일치했다. `bash scripts/test-host.sh`는 14개 통과했다. RT에서 HTTPS 다운로드와 해시 검증이 성공했고 토폴로지 해석 오류가 재현됐다. [CI 실행 기록](https://github.com/che5ya/netflix-rt/actions/runs/47545606361)

PMP Control CI는 소스 `582d0a39eb8702d322c535e4958fd90bd3e41698`에서 ARM32 빌드, 대상 검사 6개와 ZIP 업로드를 완료했다. Cloud와 CI EXE의 SHA-256은 `72c17476cdff59667bf1676c77daeb4aedfc2ad2db57853d55f13f18c4316d50`로 일치했다. `bash scripts/test-host.sh`는 14개 통과했다. RT에서 두 세션의 토폴로지 준비와 시작 이벤트를 확인했다. [CI 실행 기록](https://github.com/che5ya/netflix-rt/actions/runs/47547796418)

PMP Remote Source CI는 소스 `647c28969e180018bf05e152f7b56cc51a7702a1`에서 ARM32 빌드, 대상 검사 6개와 ZIP 업로드를 완료했다. Cloud와 CI EXE의 SHA-256은 `c37dcfb9f9ac59452cc491b1f1a559a9470e38e4469639c86a0b81ff3ca71810`로 일치했다. `bash scripts/test-host.sh`는 14개 통과했다. 이 빌드에서 PMP 리졸버 생성과 원격 소스 해석 성공, 후속 토폴로지 오류를 확인했다. [CI 실행 기록](https://github.com/che5ya/netflix-rt/actions/runs/47548956271)

PMP Remote Outputs CI는 소스 `15019be5d98d4da2f63e284787c112a8612a3df2`에서 ARM32 빌드, 대상 검사 6개와 ZIP 업로드를 완료했다. Cloud와 CI EXE의 SHA-256은 `aa5715f508ebb4b6974bf1d9cca648a0d5ab10b94df4b3777ca94e044178adcb`로 일치했다. `bash scripts/test-host.sh`는 14개 통과했다. 사용자 기기에서 비보호 영상과 보호 AAC에 동일한 원격 토폴로지 오류가 발생했다. [CI 실행 기록](https://github.com/che5ya/netflix-rt/actions/runs/47549933372) · [PMP Remote Outputs 진단 ZIP](https://github.com/che5ya/netflix-rt/actions/runs/47549933372/artifacts/15945555922)

CENC Init Data CI는 소스 `a13a82f84d9b6ab2557110798e2f68a3c42ed5bd`에서 ARM32 빌드, 메시지 형식 검사, 대상 검사 6개 및 ZIP 업로드를 완료했다. Cloud와 CI EXE의 SHA-256은 `77ffa918248ccfb967883a2e4f6b185558943dfe1262e5eeb0e966b4da63a26e`로 일치했다. `bash scripts/test-host.sh`는 14개 통과했다. 공유 HTTPS 다운로드 함수 이동 전후의 PMP Remote Outputs EXE는 SHA-256이 동일하다. 이 빌드에서 RT 키 세션 생성 성공과 라이선스 요청 콜백 시간 초과를 확인했다. [CI 실행 기록](https://github.com/che5ya/netflix-rt/actions/runs/47550673294) · [CENC Init Data 진단 ZIP](https://github.com/che5ya/netflix-rt/actions/runs/47550673294/artifacts/15945681954)

CENC Stream CI는 소스 `0666e821f87fa4f6a8e31bcd0517caa03fbf0e35`에서 ARM32 빌드, 메시지 형식 검사, 대상 검사 6개 및 ZIP 업로드를 완료했다. Cloud와 CI EXE의 SHA-256은 `1ab636bd534273e2224ffd9c33642d1b5031f2627920b4c40ebf3bc4b385b63c`로 일치했다. 호스트 테스트 14개가 통과했다. 실기기에서 스트리밍 버퍼 생성 후 첫 조각 처리 중 보호 경로 검증 오류를 확인했다. [CI 실행 기록](https://github.com/che5ya/netflix-rt/actions/runs/47551714531) · [CENC Stream 진단 ZIP](https://github.com/che5ya/netflix-rt/actions/runs/47551714531/artifacts/15945523913)

CENC PMP CI는 소스 `f4b436add8b43249b77d6d6f38f8dc80b735da3e`에서 ARM32 빌드, 메시지 형식 검사, 대상 검사 6개 및 ZIP 업로드를 완료했다. Cloud와 CI EXE의 SHA-256은 `4cb2b9ad4167c5a55d6b6d90a3a4044fb225157381d2b9d17f937c4caa184eae`로 일치했다. `bash scripts/test-host.sh`의 14개 테스트가 통과했다. 실기기에서 조합 플래그 `0x00000003`을 확인했고 첫 조각 처리 중 기본 설정과 같은 오류를 관찰했다. [CI 실행 기록](https://github.com/che5ya/netflix-rt/actions/runs/47552823257) · [CENC PMP 진단 ZIP](https://github.com/che5ya/netflix-rt/actions/runs/47552823257/artifacts/15946656888)

HOP 소스/패키지는 이 환경에 없다. 다른 앱의 실패 원인은 사용자 보고이며 직접 분석한 것으로 기록하지 않는다. Windows RT 8.1의 APPX 형식 지원과 개별 패키지 실패를 구분하되, 이 프로젝트는 최신 desktop 요구를 따른다.

2026-12-05 사용자가 저장소를 `che5ya/netflix-rt`로 rename하고 Public으로 변경했다. API에서 동일 repository ID와 `private=false`, 기본 branch `main`, 쓰기 권한을 확인했다. origin은 `https://github.com/che5ya/netflix-rt.git`로 갱신했고 checkout 경로는 `/workspace/NetflixRT`다. 현재 문서·다운로드 링크도 새 주소로 갱신했다. 과거 보고의 이전 이름/private 표시는 당시 기록이다.

사용자 클라이언트에서는 대화의 `/workspace/...zip` 링크로 다운로드하지 못했다. 파일과 GitHub 아티팩트는 정상이므로 [GitHub 아티팩트 링크](https://github.com/che5ya/netflix-rt/actions/runs/47459224008/artifacts/15905722199)를 우선 전달한다. 공개 저장소여도 Actions 아티팩트 다운로드에는 GitHub 로그인이 필요할 수 있다. Cloud의 GitHub 로그/아티팩트 CDN 차단과 사용자 브라우저 접근은 별개다. Releases 업로드는 `uploads.github.com` 접근 제한으로 실패했고 남은 release는 없었으며, 실패를 배포 성공으로 기록하지 않는다.
