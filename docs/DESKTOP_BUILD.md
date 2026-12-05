# ARM32 데스크톱 전환 — 2026-12-05

사용자가 다른 앱의 APPX 설치/실행 실패를 알리고 **Windows RT 8.1용 ARM32 Windows 데스크톱 프로그램**을 필수로 지정했다. 이 결정이 원본 핸드오프의 C#/XAML Store App 제안보다 우선한다. HOP의 소스나 실제 실패 패키지는 이 작업에 없으므로 그 앱의 실패 원인을 확인한 것으로 기록하지 않는다. Windows RT 8.1 자체의 APPX 지원 여부와 해당 패키지의 호환성은 별개다.

## 새 빌드 경로

Linux x64 Cloud → 고정 LLVM/MinGW 도구 → freestanding C/Win32 → **ARM32 desktop EXE** → PE 검사 → ZIP.

```sh
python3 scripts/install-desktop-tools.py
python3 scripts/build-desktop.py
python3 tests/DesktopBinary/check_rejections.py
```

기존 Cloud 공용 경로의 도구를 쓰려면:

```sh
NETFLIXRT_LLVM_ROOT=/workspace/.tools/llvm-mingw-20261202-ucrt-ubuntu-22.04-x86_64 python3 scripts/build-desktop.py
```

별도 Windows VM, VS 2013, APPX 서명 인증서가 이 probe 빌드에 필요하지 않다. GitHub에서도 `desktop-probe.yml`을 수동 실행하면 동일한 Linux 빌드와 검사 후 EXE/안내/보고/체크섬을 아티팩트로 올린다. 기존 Store Windows 워크플로는 `archive/store-ci`로 옮겨 비활성화한다.

## 호스트 도구와 실제 앱 의존성

- 도구 출처: [mstorsjo/llvm-mingw 20261202](https://github.com/mstorsjo/llvm-mingw/releases/tag/20261202), 소스 `10242c0ae0aa9b25d29b26065d04165da17d1f90`.
- Linux x64 archive 84,052,328 bytes. GitHub release asset이 제공한 SHA-256 `a6e2251b0e80035795726afe6b8f5be7c095826ff28434188ce18c4b82f0802b`와 일치해야 추출/실행한다. 설정은 `scripts/desktop-toolchain.json`.
- 배포 도구 이름에 `ucrt`가 있지만 **EXE에 UCRT를 링크하지 않는다**. 실제 링크는 `/nodefaultlib`와 세 시스템 import library로 한정한다. 헤더를 사용한 것과 runtime DLL 의존성을 구별한다.
- `kernel32.dll`, `user32.dll`, `gdi32.dll`의 고정 API 목록만 허용한다. CRT·CLR·지연 import가 추가되면 검사가 실패한다. `scripts/desktop-imports.json`.
- ARMNT/PE32/Thumb entry, GUI subsystem, OS 및 subsystem 6.3, AppContainer 비트 없음, ARM unwind, ASLR/NX, 재배치, 내장 Win32 manifest를 검사한다. EXE를 APPX에서 추출하거나 이름만 바꾸는 방식이 아니다.
- 미서명 진단 앱이다. 서명/기기 실행 정책을 충족했다고 주장하지 않으며 OS 설정을 바꾸는 기능은 넣지 않는다.

## API 근거와 검증 한계

창/메시지 API는 Windows 8.1보다 앞선 데스크톱 API이며 MinGW의 Win32 선언을 `WINVER/_WIN32_WINNT=0x0603`, desktop API family로 컴파일한다. [CreateWindowExW](https://learn.microsoft.com/windows/win32/api/winuser/nf-winuser-createwindowexw), [GetMessageW](https://learn.microsoft.com/windows/win32/api/winuser/nf-winuser-getmessagew), [LoadLibraryExW](https://learn.microsoft.com/windows/win32/api/libloaderapi/nf-libloaderapi-loadlibraryexw)를 기준으로 한다. DLL 검사는 Windows 8.1에서 지원하는 `LOAD_LIBRARY_SEARCH_SYSTEM32`로 시스템 디렉터리에 한정한다.

조회만 하는 export는 `MFStartup`, `MFCreateMediaSession`, `DllGetClassObject`, `MFPCreateMediaPlayer`다. 함수가 존재해도 호출·코덱·출력·DRM이 성공한 것은 아니다. 사용자 기기의 실제 DLL/export와 ARM desktop loader 동작은 실행 보고로 확인해야 한다.

첫 게이트는 [DESKTOP_QUICKSTART](DESKTOP_QUICKSTART.md)에 따른 **RT_DESKTOP_LAUNCH_VERIFIED**다. 그 다음 데스크톱 Media Foundation으로 비보호 재생을 구현한다. Store용 PlayReady 2.11 SDK는 desktop 프로세스에서 사용 가능하다는 근거가 없으므로 재사용을 전제하지 않는다. 정상적인 ARM desktop 보호 경로가 입증되지 않으면 DRM/Netflix 단계는 BLOCKED로 유지한다.

## 실제 검증 결과

[Linux CI 47459224008](https://github.com/che5ya/netflix-rt/actions/runs/47459224008)는 도구 fresh 설치부터 EXE 검사/6개 테스트/업로드까지 성공했다. job 20초, native build와 검사 step은 API 시간 기록상 1초 미만이었다. 소스 `6e5907782c2813cbad622c1bd39e8b0fa052bf4b`에서 생성한 EXE 6,656 bytes의 SHA-256은 Cloud local 빌드와 동일했다. 구체적인 헤더/해시/아티팩트는 [CI 기록](research/desktop-build-ci.json)을 참고한다.

2026-12-05 사용자 기기에서 데스크톱 창과 구성요소 진단 버튼이 동작했다. 미디어 DLL 4개의 로드와 함수 주소 조회를 확인했다. 다음 검증은 Media Foundation 초기화 및 비보호 영상·음성 출력이다. [실기기 기록](CHECKPOINT.md#surface-rt-실기기-확인-2026-12-05-kst)

## 비보호 MP4 재생 진단

```sh
python3 scripts/build-desktop.py --media
python3 tests/DesktopBinary/check_rejections.py --media
```

`samples/DesktopMedia`의 네이티브 EXE는 GUI 스레드에서 COM을 초기화하고 System32의 `mfplat.dll`과 `mfplay.dll`을 로드한다. `MFStartup`과 `MFPCreateMediaPlayer`를 호출한 후 비동기로 로컬 MP4를 연다. 미디어 항목의 `IsProtected`, 영상 및 음성 스트림 존재를 확인한 뒤 테스트 재생을 시작한다. 재생 제어와 파일 열기는 MFPlay 이벤트로 상태를 갱신한다. 앱은 DLL·함수 조회, 미디어 준비·재생 오류에 대해 단계와 숫자 코드만 표시한다.

MFPlay의 Windows 데스크톱 API 문서와 ARM용 MinGW 헤더에서 호출 규약·함수·이벤트를 확인했다. 기본 콜백은 플레이어를 만든 스레드에서 실행된다. 렌더링 창은 `WM_PAINT`에서 `UpdateVideo`를 호출한다. [MFPlay 초기화와 콜백](https://learn.microsoft.com/windows/win32/medfound/getting-started-with-mfplay) · [IsProtected](https://learn.microsoft.com/windows/win32/api/mfplay/nf-mfplay-imfpmediaitem-isprotected) · [UpdateVideo](https://learn.microsoft.com/windows/win32/api/mfplay/nf-mfplay-imfpmediaplayer-updatevideo)

빌드 검사는 ARMNT, OS/subsystem 6.3, Windows GUI, AppContainer 없음, CRT/CLR 없음과 시스템 DLL별 허용 import를 확인한다. 파일 선택과 COM 초기화를 위해 `comdlg32.dll`, `ole32.dll`을 사용한다. 공식 MP4의 원본 URL·크기·SHA-256을 검증했고 `ffprobe`로 H.264/AAC를 확인했다. 2026-12-05 사용자 기기에서 영상·음성 출력에 성공했다. [재생 시험 절차](DESKTOP_MEDIA_TEST.md)

## 보호 미디어 세션 진단

`python3 scripts/build-desktop.py --pmp`로 ARM32 EXE를 빌드하고 `python3 tests/DesktopBinary/check_rejections.py --pmp`로 대상 형식을 검사한다. 보호 세션 생성 API와 종료 호출은 MinGW ARM의 `mfidl.h` 선언 및 Microsoft 공식 문서에 맞췄다. 2026-12-05 사용자 기기에서 보호 세션 생성과 종료가 성공했다. [시험 안내](DESKTOP_PMP_TEST.md)

`python3 scripts/build-desktop.py --playready`는 데스크톱 Media Engine의 `IsTypeSupported`와 원본 보호 파일에 대한 `MFRequireProtectedEnvironment`를 실행하는 ARM32 EXE를 빌드한다. `python3 tests/DesktopBinary/check_rejections.py --playready`로 대상 형식을 검사한다. Microsoft API 문서와 ARM 헤더에서 클래스와 함수 선언을 확인했다. [PlayReady 호환성 시험](DESKTOP_PLAYREADY_TEST.md)

`python3 scripts/build-desktop.py --license`는 Windows 8.1의 `IMFMediaKeys`와 `IMFMediaKeySession`으로 공식 시험 라이선스를 교환하는 ARM32 EXE를 빌드한다. 출처와 SHA-256이 고정된 단일 샘플만 허용한다. WinHTTP로 Microsoft 공식 테스트 서버에 TLS 1.2 연결을 사용하며, 서버가 보낸 라이선스 응답은 Windows에 전달한다. 보고에는 단계, HRESULT 및 HTTP 상태 숫자만 표시한다. Linux CI는 요청 형식 검사와 ARM32 바이너리 검사를 실행한다. [라이선스 시험 안내](DESKTOP_LICENSE_TEST.md)

`python3 scripts/build-desktop.py --pmp-topology`는 같은 비보호 영상과 EVR 토폴로지를 일반 세션과 기본 보호 세션으로 비교하는 ARM32 EXE를 빌드한다. 같은 실행 파일에서 공식 보호 샘플도 시험할 수 있다. `python3 tests/DesktopBinary/check_rejections.py --pmp-topology`로 바이너리를 검사한다. 런타임 보고는 토폴로지 준비, 세션 시작, 콘텐츠 활성화 요청 및 이벤트 상태를 분리한다. [미디어 세션 대조 시험 안내](DESKTOP_PMP_TOPOLOGY_TEST.md)

이 진단은 Windows Media Engine을 보호 콘텐츠 모드로 만들고, 메타데이터가 준비된 뒤 키 객체를 연결한다. `NeedKey` 콜백이 돌려준 초기화 데이터로 세션을 만든 다음 공식 라이선스 요청 콜백을 기다린다. MinGW에 선언이 없는 인터페이스는 Microsoft SDK의 IID·vtable 순서를 확인해 최소 ABI 선언을 사용한다. [ABI 근거 및 실기기 경과](PLAYREADY_RESEARCH.md#현재-판단)
