# ARM32 데스크톱 아키텍처

2026-12-05 사용자의 최신 지시가 원본의 Store/XAML 제안을 대체한다. 현재 첫 게이트는 기존 Windows RT 8.1 기기에서 **native ARM32 desktop 프로세스가 창을 띄우는지** 확인하는 것이다.

```mermaid
flowchart LR
    BUILD[Linux LLVM cross build] --> PE[ARMNT desktop EXE / PE 검사]
    PE --> PROBE[Win32 창 · 시스템 DLL/export 관찰]
    PROBE --> DEVICE[Surface RT 실기기 실행 확인]
    DEVICE --> CLEAR[후속: 데스크톱 비보호 미디어]
    CLEAR --> DRM[별도 게이트: 정상 보호 경로 가능성]
```

- `samples/DesktopProbe/main.c`: freestanding C, 자체 native entry point, 기본 Win32 창/버튼. .NET/CRT/Store 초기화가 없다. 장치 정책을 바꾸지 않는다.
- 구성요소 버튼: 시스템 디렉터리의 mfplat/mf/evr/mfplay DLL과 알려진 export 존재만 관찰한다. DRM 초기화나 재생은 하지 않는다. 고정 이름·결과·숫자 오류만 표시한다.
- `scripts/inspect-desktop-pe.py`: 실제 EXE의 target, AppContainer, OS/subsystem, import whitelist, CLR/TLS, unwind, ASLR/NX, manifest를 검증한다. 실기기 실행 성공을 판정하지 않는다.
- 과거 `samples/PlayReadyPoC`는 보관한다. C# 상태/진단 로직의 요구사항은 참고할 수 있지만 XAML MediaElement와 Store PlayReady SDK를 desktop에 그대로 연결하지 않는다.

다음 구현은 기기 보고 이후 Windows 8.1 desktop Media Foundation의 비보호 경로를 최소 단위로 검증한다. 정상 ARM desktop DRM 경로가 입증되지 않은 상태에서 PlayReady나 Netflix 재생을 약속하지 않는다. M4 이전 서비스 코어·인증·제품 UI를 구현하지 않는다.
