# NetflixRT — Codex Cloud 개발 Handoff

> **문서 기준일:** 2026-12-04 (KST)  
> **문서 목적:** ChatGPT에서 검토한 NetflixRT 프로젝트의 의사결정, 기술 조사 결과 및 개발 계획을 Codex Cloud의 신규 개발 세션으로 이관한다.  
> **현재 상태:** 사전 기술 조사 및 설계 완료. 저장소 초기화, SDK 설치, 소스 이전, ARM32 빌드, 실기기 재생 시험은 아직 완료되지 않았다.  
> **예정 저장소:** `che5ya/NetflixRT` (실제 존재 여부와 접근 권한은 Codex에서 확인할 것)  
> **문서 성격:** 요구사항 및 기술 검증 계획. 실행 가능한 구현 또는 재생 성공을 보증하는 문서가 아니다.

---

## 0. Codex에게 전달하는 핵심 지시

이 프로젝트는 탈옥된 Surface RT 1세대의 **Windows RT 8.1에서 Netflix를 시청할 수 있는 경량 ARM32 네이티브 앱**의 개발 가능성을 검증하는 프로젝트이다. 가칭은 **NetflixRT**이다.

- Windows RT 8.1을 최우선이자 최초 릴리스의 유일한 대상 OS로 유지한다. Windows 10 ARM32나 ARM64로의 전환을 해결책으로 삼지 않는다.
- Kodi용 `CastagnaIT/plugin.video.netflix`의 구현을 참고하되, Kodi 전체를 포팅하지 않는다.
- C# / XAML Windows 8.1 Store App을 우선 검토하고, DRM은 Windows 8.1용 Microsoft PlayReady SDK와 운영체제의 보호된 재생 경로를 사용한다.
- 브라우저나 대규모 런타임을 추가하지 않고 OS 내장 기능을 활용한다. 필요한 경우에만 C++/CX 네이티브 컴포넌트를 도입한다.
- **첫 개발 목표는 Microsoft가 제공하는 합법적인 PlayReady 테스트 콘텐츠의 ARM32 재생 PoC이다.** 실제 Netflix 연동과 GUI 개발은 후속 게이트를 통과한 뒤 착수한다.
- Codex Cloud에서는 코드 작성, 조사, 테스트, PR을 수행한다. Windows 8.1 전용 SDK 빌드 및 Surface RT 실기기 시험을 수행하지 못하는 경우 성공으로 기록하지 않는다.
- 정상적인 인증·라이선스 발급·보호된 재생을 전제한다. 콘텐츠 보호를 무력화하거나 서비스의 클라이언트 인증·접근 제한을 회피하는 구현은 범위에 포함하지 않는다.

## 1. 프로젝트 배경과 목표

### 1.1 배경

사용자는 Surface RT 1세대(Tegra 3)를 보유하고 있으며, 시스템 리소스 사용량을 최소화하기 위해 Windows RT 8.1로 초기화한 뒤 탈옥을 적용했다고 설명했다. Windows 10 ARM32의 설치를 전제로 하지 않는다.

기존에 Windows RT용 VLC 및 기타 오픈소스 앱 포팅을 검토했고, Varan(UXP 기반 ARM32 브라우저)에서도 현대 Netflix 및 Disney+ 재생은 어렵다는 문제에서 출발했다. Varan에 웹앱을 감싸거나 브라우저 UI만 변경하는 것은 DRM 및 서비스 호환성 문제를 해결하지 못한다.

기존 Kodi용 비공식 Netflix 클라이언트에서 서비스 연동 구조를 참고하고 Windows의 공식 DRM 인프라와 네이티브 미디어 계층을 이용하는 독립 앱을 검토한다.

### 1.2 프로젝트 분리

초기 검토에서는 범용 `StreamRT` 미디어 클라이언트를 고려했으나, 사용자는 OTT별 독립 애플리케이션을 선호한다고 명확히 결정했다.

| 프로젝트 | 범위 |
|---|---|
| `NetflixRT` | 이번 개발 대상. Netflix 연동 연구 및 Windows RT 네이티브 플레이어 |
| `DisneyPlusRT` | 추후 별도 프로젝트. 이번 개발 범위에 포함하지 않음 |
| `StreamRT` | 통합 서비스 앱으로는 추진하지 않음 |

추후 DisneyPlusRT를 개발할 경우 검증된 미디어 처리 컴포넌트를 공유할 수 있지만, 현재는 멀티 서비스 프레임워크나 공용 SDK를 선제적으로 구현하지 않는다. NetflixRT라는 이름은 작업용 가칭이며 Netflix 공식 제품이나 제휴 앱이 아니다. 공개 전 상표 및 배포 정책을 확인한다.

### 1.3 성공의 정의

최종 목표는 실제 Surface RT에서 유료 구독자가 권한을 부여받은 Netflix 콘텐츠를 정상 인증과 라이선스를 통해 시청하는 것이다. 단, Netflix 측의 공식 지원·허가 및 호환성 여부는 아직 확인되지 않았다. 서버가 호환 라이선스를 발급하지 않거나 서비스 정책상 접근을 허용하지 않는다면 그 지점에서 서비스 연동은 중단하고 결과를 기록한다. 일반적인 보호 스트림 재생 PoC의 성공을 Netflix 재생 성공으로 표현하지 않는다.

## 2. 확정 요구사항 및 설계 결정

| 항목 | 기준 |
|---|---|
| OS | Windows RT 8.1 |
| CPU 아키텍처 | ARM32 / ARMv7 |
| 1차 기기 | Microsoft Surface RT 1세대, NVIDIA Tegra 3, RAM 2GB, 1366×768 |
| 추가 기기 | Surface 2 / Tegra 4 (초기 PoC 이후 검토) |
| 실기기 환경 | 초기화 후 탈옥된 Windows RT 8.1 (사용자 확인) |
| 앱 형태 | Windows 8.1 Store App / WinRT / ARM APPX 우선 |
| 기본 언어·UI | C# / XAML, Windows 8.1 호환 API |
| 네이티브 보조 컴포넌트 | 필요한 경우 C++/CX 및 Windows 8.1 호환 Media Foundation API |
| DRM | PlayReady Client SDK for Windows 8.1 Store Apps |
| 미디어 | H.264 / AAC, OS 내장 미디어 파이프라인 활용 |
| 스트리밍 | MPEG-DASH 호환성 우선 검증, 지원 가능한 공식 보호 스트림으로 시험 |
| 개발 환경 | Codex Cloud + GitHub + 별도 Windows x64 레거시 빌드 환경 |
| 배포 | ARM APPX, 적법한 서명·설치 절차 확인 |
| 외부 서버 | 최종 앱은 추가 중계·프록시 서버를 요구하지 않는 것이 목표 |
| 참조 소스 | CastagnaIT 및 관련 포크 (라이선스 확인 후 선별 재사용) |
| 저장소 | `che5ya/NetflixRT` 독립 저장소 권장 |

**사용자가 확정한 것:** Windows RT 8.1 우선, 기존 Surface RT의 탈옥 상태, 경량성, Netflix/Disney+ 앱 분리, Codex Cloud 중심 개발.

**이전 대화에서 제안된 것:** C#/XAML, APPX, MIT 기반 독립 저장소, VS 2013, 계층형 아키텍처, 성능 목표. 이들은 실험 결과에 따라 조정 가능하되 OS/아키텍처의 확정 조건을 변경하지 않는다.

### 2.1 금지하거나 초기 범위에서 제외할 의존성

- Chromium, Electron, WebView2, Kodi 전체, 추가 Python 런타임, Widevine CDM을 배포 필수 요소로 삼지 않는다.
- .NET 6/8/10 등 최신 .NET, Windows 10 전용 WinRT API를 실제 Windows 8.1 앱에 도입하지 않는다.
- FFmpeg, MySQL, 서버 미들웨어는 최초 PoC에 포함하지 않는다.
- Windows RT 8.0, Windows 10 ARM32 build 15035, ARM64 지원은 초기 범위 밖이다.
- 오프라인 다운로드, 1080p/4K, HDR, Dolby Atmos, 광고형 요금제의 광고 처리, 라이브 스트리밍은 첫 릴리스의 목표가 아니다. 서비스가 요구하는 기능을 임의 생략하거나 우회하지 않는다.

## 3. 사전 조사 결과: CastagnaIT

### 3.1 원본 저장소 상태

- Repository: <https://github.com/CastagnaIT/plugin.video.netflix>
- 기본 브랜치: `master`
- `addon.xml` 확인 버전: `1.23.5+matrix.1`; 변경 내역에 표기된 버전 날짜 2025-08-24.
- Python 3 기반 Kodi 애드온. Kodi 19~22 지원 표기가 존재한다.
- 원본 README는 Netflix 측 변경으로 재생이 제한되었고 개발이 중단되었다고 경고한다. 일부 Linux/Android 기기의 SD 재생만 가능한 경우가 있다고 설명한다.
- 상위 라이선스는 MIT. 저장소 내 `LICENSES/GPL-3.0-only.md`도 확인되었으므로 개별 파일별 SPDX 및 제3자 코드의 라이선스를 반드시 확인한다.
- 참고: [README](https://github.com/CastagnaIT/plugin.video.netflix/blob/master/README.md), [addon.xml](https://github.com/CastagnaIT/plugin.video.netflix/blob/master/addon.xml), [LICENSE.md](https://github.com/CastagnaIT/plugin.video.netflix/blob/master/LICENSE.md).

### 3.2 PlayReady 전환 가능성을 시사하는 원본 이슈

[Issue #1627](https://github.com/CastagnaIT/plugin.video.netflix/issues/1627) (2023-09-20 등록)에서 원본 개발자는 Windows에서 Widevine 대신 PlayReady를 이용하는 방법을 향후 대안으로 언급했다. Kodi 기반에서는 InputStream Adaptive에 PlayReady 지원을 먼저 구현해야 한다는 제약도 설명했다.

이것은 **연구 방향의 근거**이지, NetflixRT에서 실제 라이선스를 발급받았거나 재생에 성공했다는 증거는 아니다. 원본의 현대 Widevine 재생 문제와 Windows RT의 구형 PlayReady 호환성은 서로 다른 문제이다.

### 3.3 소스코드 구조 및 재사용 계획

기존 Python 소스는 C#으로 기계 번역하기보다는 기능 및 데이터 모델을 선별해 다시 설계한다. 재사용 등급은 코드의 연구 가치이며 현대 Netflix 서버에서 작동한다는 보장이 아니다.

| 원본 모듈 (`resources/lib/` 기준) | 역할 | 처리 방향 |
|---|---|---|
| `services/nfsession/session/access.py` | 계정 접근, 세션 관리 | 설계 참고; 공식 허용 여부 확인 |
| `services/nfsession/session/cookie.py` | 쿠키 관리 | 설계 참고; 민감 정보 보호 |
| `services/nfsession/session/http_requests.py` | HTTP 통신 | Windows 8.1 호환 HTTP 계층으로 대체 |
| `services/nfsession/session/path_requests.py` | 콘텐츠 조회 | 데이터 모델과 책임 분석 |
| `services/nfsession/msl/msl_requests.py` | MSL 요청·응답 처리 | 프로토콜 구조 참고, 허용되는 연동 범위만 구현 |
| `services/nfsession/msl/msl_request_builder.py` | 요청 데이터 구성 | 구조 참고 |
| `services/nfsession/msl/default_crypto.py` | MSL 통신 암호화 | 플랫폼 암호화 API 호환성 검토; 콘텐츠 DRM과 분리 |
| `services/nfsession/msl/profiles.py` | 영상 프로파일 | 코덱 및 스트림 형식 조사 |
| `services/nfsession/msl/msl_handler.py` | Manifest·라이선스 관련 연동 | 의존성 및 인터페이스 분석; DRM 연동은 별도 검증 |
| `services/nfsession/msl/converter.py` | Netflix Manifest를 MPEG-DASH로 변환 | 포맷 구조 분석; 보호 정보는 정당한 라이선스와 일치해야 함 |
| `services/nfsession/msl/events_handler.py` | 시청 이벤트 | 후속 검토 |
| `services/http_server.py` | 내부 HTTP 프록시 및 IPC | 그대로 포팅하지 않음; 인프로세스 호출 우선 |
| `navigation/player.py` | Kodi 재생 및 InputStream Adaptive 설정 | 재작성 |
| `globals.py` | Kodi 전역 상태 | 재작성; 전역 상태 의존 최소화 |
| `kodi/`, `navigation/` | Kodi UI, 탐색 | XAML 네이티브 UI로 대체 |
| `database/` | 캐시 및 라이브러리 | 필요 범위만 경량화 |

원본 소스: <https://github.com/CastagnaIT/plugin.video.netflix/tree/master/resources/lib>

### 3.4 핵심 기술 구분

- `profiles.py`에서 `playready`가 포함된 H.264 프로파일 명칭이 확인되었다. 이것은 인코딩 프로파일 이름이며 PlayReady DRM 구현이 존재하거나 서비스가 구형 PlayReady를 허용한다는 증거는 아니다.
- `msl_handler.py`, `converter.py`, `navigation/player.py`는 실제 Widevine 중심 구현에 의존한다.
- **MSL(Message Security Layer) 통신 보호와 영상 콘텐츠 DRM은 별도 계층**이다. MSL 통신의 구현 또는 로그인 성공만으로 보호 콘텐츠의 재생이 가능해지지 않는다.
- PlayReady와 Widevine은 단순 설정 변경으로 서로 대체할 수 없다. 서버가 제공하는 콘텐츠 보호 형식, 지원되는 클라이언트 및 라이선스, OS 미디어 경로가 모두 일치해야 한다.
- 원본에는 Kodi 전역 상태, Kodi API, InputStream Adaptive 전용 확장에 대한 결합이 상당하므로 독립 앱으로의 이전은 새 구현에 가깝다.

### 3.5 최근 포크 조사 (이전 대화 기준)

원본 이슈 댓글에서 다음 프로젝트의 Linux/ARM Linux 환경 재생 성공 보고를 확인했다. 모두 Widevine 기반이며 Windows RT 8.1 / PlayReady에서 검증된 사례가 아니다. 개발 재개나 최신 버전은 새로운 Codex 작업에서 재확인할 것.

| 후보 | 이전에 확인한 사항 | 링크 |
|---|---|---|
| lekma | 2.0.x 버전의 Kodi 22/Linux 재생 보고 | <https://github.com/lekma/plugin.video.netflix> |
| atrHusK | 2.0.7-dev5의 Raspberry Pi 4/5 재생 보고 | <https://github.com/atrHusK/plugin.video.netflix> |
| SchapplM | 2026-11 Linux x86-64 호환성 개선 보고 | <https://github.com/SchapplM/plugin.video.netflix/commits/htpc-fixes> |

관련 논의: <https://github.com/CastagnaIT/plugin.video.netflix/issues/1627#issuecomment-7086940193>

재조사 시 정상적으로 이용 허가를 받은 서비스 범위 안에서 공개 코드의 아키텍처와 호환성 변경사항을 비교한다. 인증 제한 회피, 장치 식별 위조, DRM 비밀정보 추출 등의 변경은 이전 대상에서 제외한다.

## 4. 핵심 기술 문제 및 타당성

| 검증 항목 | 초기 평가 | 비고 |
|---|---|---|
| ARM32 Windows 8.1 네이티브 GUI | 높음 | 실제 APPX 설치 시험 필요 |
| CastagnaIT 구조의 선별 재구현 | 높음 | 호환 API 및 정책 확인 |
| Microsoft PlayReady 테스트 콘텐츠 | 실험 가치 높음 | 실제 SDK 확보·런타임 초기화·정상 라이선스 확인 필요 |
| Windows RT의 MPEG-DASH 재생 | 불확실 | Windows 10의 AdaptiveMediaSource 사용 불가 |
| 탈옥 상태의 Protected Media Path | 미확인 | 탈옥 여부와 DRM 신뢰 상태는 별개 |
| Netflix 실제 정상 라이선스 발급 | 낮음 / 미검증 | 서버 측 지원·허가 및 정책 의존 |
| Netflix 지속적 서비스 호환성 | 낮음 / 미검증 | 공개 재생 API 부재 및 서버 변경 위험 |

이 표는 공학적 정성 평가이며 측정된 성공 확률이 아니다.

### 4.1 Windows RT 8.1의 미디어/DRM 제약

- Windows 8.1용 PlayReady SDK의 과거 배포 페이지가 확인되었지만 현재 다운로드, 설치, ARM 라이브러리 포함, 재배포 조건을 직접 검증하지 않았다.
- `Microsoft.Media.PlayReadyClient` 계열의 Windows 8.1용 API를 실제 SDK 문서와 샘플에서 확인한다. Windows 10 `Windows.Media.Protection.PlayReady` 코드를 그대로 사용하지 않는다.
- `Windows.Media.Streaming.Adaptive.AdaptiveMediaSource`는 Windows 10 계열 API이며 Windows RT 8.1의 해결책으로 가정할 수 없다.
- Windows 8.1용 Smooth Streaming SDK는 후보이지만 MPEG-DASH 지원의 근거가 되지 않는다. 실제 지원 포맷, ARM 빌드, DRM 결합 경로를 검증한다.
- MPEG-DASH에서 필요한 세그먼트 처리, 보호된 미디어 데이터의 전달, 탐색 및 버퍼링이 Windows 8.1 API에서 지원 가능한지 확인한다. 미디어 보호 데이터를 일반 비보호 파이프라인으로 빼내는 방식은 채택하지 않는다.
- PlayReady 세대별로 AES-CTR/CENC, AES-CBC/CBCS 및 보안 수준 지원에 차이가 있다. 실제 Surface RT 클라이언트 버전·지원 기능·라이선스 정책은 측정할 것. 일반적인 PlayReady 버전 비교만으로 Netflix 호환성을 단정하지 않는다.

### 4.2 탈옥과 APPX 설치

사용자는 탈옥 상태라고 보고했다. 이를 개발 대상 환경으로 사용하되, 탈옥이 APPX 서명, 개발자 라이선스, 사이드로딩 및 보호된 미디어 경로의 모든 요구사항을 해결한다고 가정하지 않는다.

정상적인 패키지 서명·배포 방법과 SDK 라이선스를 검토하고, 실제 장치에서 설치 및 재생을 각각 시험한다. 탈옥된 기기의 DRM 초기화가 실패하면 원인을 기록하고 보호 체계를 해제하여 해결하지 않는다. 순정 RT와의 비교는 가능할 때만 시행하며, 사용자의 기기를 초기화하거나 상태를 변경하는 것은 이번 지시 범위에 포함하지 않는다.

## 5. 경량 앱 아키텍처 (제안)

기본 형태는 C# 5 / XAML 기반 Windows 8.1 Store App이며, 네이티브 기능이 필요할 때만 C++/CX를 사용한다. C# 5는 VS 2013을 선택할 경우의 보수적인 호환 기준이다. 실제 SDK 및 프로젝트 형식에 따라 확인한다.

```mermaid
flowchart TD
    UI[Presentation: XAML / MVVM] --> APP[Application: Use Cases]
    APP --> CORE[Core: Models / Session / Catalog]
    APP --> PLAYER[Media: Playback Controller]
    CORE --> HTTP[Platform: HTTP / Secure Storage]
    HTTP --> NETFLIX[Netflix: Authorized Service Access]
    PLAYER --> PR[PlayReady SDK for Windows 8.1]
    PR --> MF[Windows Protected Media Pipeline]
    MF --> GPU[Tegra 3 H.264 Decoder / Display]
```

초기 PoC에는 Netflix 서비스 접근 모듈이 필요하지 않다. Microsoft의 테스트 콘텐츠를 통해 Media/PlayReady 계층만 검증한다.

### 5.1 설계 원칙

- MVVM: 화면과 UI 상태 및 명령을 분리한다. 외부 MVVM 라이브러리를 필수화하지 않는다.
- Adapter: 플랫폼 전용 DRM·미디어 기능을 분리한다. 정상 DRM 인터페이스 사용을 전제로 한다.
- Repository: 콘텐츠 메타데이터 및 캐시의 저장 방식을 추상화한다. 필요성이 생길 때 도입한다.
- Dependency Injection: 생성자 주입 등 단순한 방식부터 사용한다. 무거운 DI 컨테이너는 도입하지 않는다.
- 네트워크 I/O는 비동기로 처리하고 취소·타임아웃·오류 복구를 고려한다.
- 이미지 목록 가상화, 제한된 캐시, 불필요한 동시 네트워크 요청 억제를 적용한다.
- 비밀번호, 쿠키, 토큰, DRM 라이선스 응답 등 민감 정보를 로그, PR, 테스트 fixture에 남기지 않는다. SDK가 제공하는 보호 저장소를 검토한다.
- 테스트 가능한 작은 단위로 작성한다. MSL과 미디어 DRM의 암호화 책임을 혼합하지 않는다.

### 5.2 저장소 구조 (목표)

초기부터 빈 디렉터리와 프로젝트를 과도하게 생성하지 않는다. M0에는 문서와 PoC 중심으로 시작하고 이후 필요한 컴포넌트를 추가한다.

```text
NetflixRT/
├── AGENTS.md
├── README.md
├── LICENSE                 # 라이선스 검토 후 확정
├── NOTICE                  # 가져온 소스 및 저작권 귀속
├── docs/
│   ├── REQUIREMENTS.md
│   ├── ARCHITECTURE.md
│   ├── UPSTREAM_ANALYSIS.md
│   ├── BUILD_GUIDE.md
│   ├── PLAYREADY_RESEARCH.md
│   ├── COMPATIBILITY.md
│   ├── TEST_PLAN.md
│   └── ROADMAP.md
├── samples/
│   └── PlayReadyPoC/
├── src/                    # Phase 0 이후 점진적으로 추가
│   ├── NetflixRT.Core/
│   │   ├── Authentication/
│   │   ├── Catalog/
│   │   ├── Session/
│   │   ├── MSL/
│   │   └── Models/
│   ├── NetflixRT.Media/
│   │   ├── Manifest/
│   │   ├── PlayReady/
│   │   ├── Playback/
│   │   └── Subtitles/
│   └── NetflixRT.App/
│       ├── Views/
│       ├── ViewModels/
│       ├── Controls/
│       └── Assets/
├── tests/
├── scripts/
└── .github/
    └── workflows/
```

솔루션과 레거시 프로젝트 파일은 실제 Windows 8.1 SDK를 확인한 뒤 생성한다. 최신 `dotnet new` 템플릿으로 실제 대상 앱을 만들어 놓고 Windows RT 호환이라고 주장하지 않는다.

## 6. 성능 및 제품 범위

| 항목 | 제안 목표 (미측정) |
|---|---|
| 패키지 크기 | 20MB 이하 (가능한 경우; SDK 프레임워크 의존성과 별도 구분) |
| GUI 대기 메모리 | 80MB 이하 목표 |
| 영상 재생 메모리 | 200MB 이하 목표 |
| 초기 실행 시간 | 3초 이내 목표 |
| 초기 영상 | H.264 / AAC, SD 480p급 |
| 확장 목표 | 720p, 24~30 FPS |
| 하드웨어 디코딩 | 가능한 OS 보호 미디어 경로로 활용, 실제 가속 여부 검증 |
| 입력 | 터치 및 기본 키보드·마우스 지원 |
| 자막 | 한국어 포함, 접근이 허가된 자막 형식 지원 |
| 추가 서버 | 원칙적으로 필요 없음 |

위 숫자는 이전 대화에서 제안된 비기능 요구사항이며 실제 벤치마크가 아니다. 480p/720p는 재생이 허용되는 호환 스트림의 성능 목표일 뿐 Netflix가 해당 해상도를 제공한다는 뜻이 아니다. 첫 PoC는 공식 테스트 콘텐츠의 재생 자체를 우선한다. 측정 시 앱 메모리와 시스템/미디어 프로세스 메모리, 첫 화면 표시 시간과 실제 재생 시작 시간을 구분한다.

### 최초 제품 기능 (서비스 검증 성공 후)

1. 정상 로그인 및 프로필 선택.
2. 콘텐츠 목록, 영화/시리즈 검색, 상세 정보.
3. 재생, 일시 정지, 탐색, 전체 화면.
4. 음성 및 자막 선택.
5. 찜 목록과 이어 보기 (후속 구현 가능).
6. 오류 진단 화면: 네트워크/인증/미디어 초기화/DRM/디코딩 오류를 구별한다.

GUI는 1366×768 가로 화면과 터치를 기준으로 설계한다. 원본 Netflix UI를 그대로 복제하거나 공식 상표 자산을 무단 배포하지 않는다.

## 7. Codex Cloud 및 Windows 빌드 환경

### 7.1 환경 분리

```mermaid
flowchart LR
    DEV[Codex Cloud: code / analysis / tests] --> REPO[GitHub: che5ya/NetflixRT]
    REPO --> WIN[Windows x64 legacy build VM]
    WIN --> ART[Signed ARM APPX artifact]
    ART --> RT[Surface RT 8.1 hardware test]
    RT --> REPORT[Sanitized test reports]
    REPORT --> REPO
```

현재 사용 중인 PC에 소스 개발 환경을 종속시키지 않는다. 단, ARM32 Windows 8.1 앱의 실제 빌드는 Windows 전용 레거시 SDK가 필요하다. Codex Cloud의 기본 Linux 컨테이너에서 이 SDK를 설치하거나 실행할 수 있다고 가정하지 않는다. Codex Cloud의 현재 환경/권한은 작업 시작 시 확인한다.

| 환경 | 역할 |
|---|---|
| Codex Cloud | 소스 분석, 설계, 호환 코드 작성, 플랫폼 독립 테스트, 리뷰 및 PR |
| GitHub | 형상관리, 이슈, 문서, 코드 리뷰, 테스트 로그 관리 |
| 별도 Windows x64 VM | Windows 8.1 SDK, PlayReady SDK 설치·빌드·패키징 |
| GitHub Actions | 플랫폼 독립 CI, 추후 Windows 빌드 자동화 |
| Surface RT | ARM32 설치, 터치 및 미디어 재생, 성능 실측 |

### 7.2 Codex 환경 설정 (제안, 아직 생성하지 않음)

- Name: `NetflixRT-Development`
- Repository: `che5ya/NetflixRT` (생성 및 연결 여부 확인)
- 초기 Visibility: Private 권장. 사용자의 명시적인 공개 결정 전 공개하지 않는다.
- Default branch: `main` 권장.
- Reference repositories: CastagnaIT 및 위 포크. 명시적 버전/커밋으로 고정하여 분석한다.
- Runtime: Git, Python 분석 도구, 호환 C# 코드의 플랫폼 독립 테스트에 필요한 도구만 설치.
- Internet access: 필요한 공개 공식 문서 및 저장소에 최소 권한 접근.
- Secrets: 초기에는 불필요. Netflix 계정 비밀번호나 세션 정보를 Codex 환경 변수에 등록하지 않는다.
- Setup script: 실제 사용 가능한 런타임을 확인한 뒤 재현 가능한 형태로 작성한다. SDK 설치를 가정한 가짜 스크립트를 만들지 않는다.

참고: <https://learn.chatgpt.com/docs/environments/cloud-environments> (이전 대화에서 안내한 문서 URL. 변경 또는 이전 여부를 재확인할 것.)

### 7.3 레거시 빌드 VM (제안)

| 항목 | 초기 후보 |
|---|---|
| OS | Windows 10 x64 VM (VS 2013 및 SDK 설치 호환성 검증 필요) |
| CPU / RAM / Disk | 4 vCPU / 8GB / 100GB |
| IDE | Visual Studio 2013 Update 5 |
| SDK | Windows 8.1 SDK 및 Windows 8.1용 Store App 도구 |
| DRM SDK | PlayReady Client SDK for Windows 8.1 Store Apps |
| 선택 SDK | Smooth Streaming Client SDK for Windows 8.1 (필요성과 지원 확인 후) |
| MSBuild | 12.0 후보 |
| Build configuration | Debug/Release, ARM |
| Artifacts | APPX, 필요한 적법한 의존 패키지, 빌드 로그, SHA-256 |
| CI | 필요 시 GitHub Actions self-hosted runner |

VS 2013 및 레거시 SDK의 설치 가능 여부, 라이선스, Windows 10에서의 작동, ARM 컴포넌트와 서명 도구를 직접 검증해야 한다. 설치 파일을 저장소에 무단 커밋하지 않는다. 지원 종료된 Windows와 개발 도구는 격리된 VM에서 운용하고 외부 네트워크 노출을 최소화한다. 자체 호스팅 러너는 신뢰하지 않는 외부 PR의 코드를 실행하지 않도록 구성한다. GitHub의 일반 hosted Windows runner에 VS 2013과 레거시 SDK가 있다고 가정하지 않는다.

### 7.4 테스트 상태의 구분

각 PR 및 릴리스 노트에 아래 상태를 구분한다.

- `SOURCE_REVIEWED`: 소스 및 문서 정적 분석만 완료.
- `HOST_TESTED`: 플랫폼 독립 테스트를 개발 호스트에서 수행.
- `ARM_BUILD_VERIFIED`: 실제 Windows SDK로 ARM APPX 빌드 성공.
- `RT_INSTALL_VERIFIED`: Surface RT 8.1에서 패키지 설치 및 시작 성공.
- `RT_MEDIA_VERIFIED`: 실기기에서 합법적인 테스트 미디어 재생 성공.
- `RT_DRM_VERIFIED`: 실기기에서 정상 라이선스를 받은 공식 보호 테스트 스트림 재생 성공.
- `NETFLIX_PLAYBACK_VERIFIED`: 허용된 Netflix 콘텐츠의 실제 정상 재생을 시험해 성공한 경우에만 사용.

단위 테스트, 시뮬레이션, x64 실행은 ARM32 빌드/실기기/DRM 검증과 동등하지 않다. 검증하지 못한 항목은 `NOT_RUN`, 실패는 `FAIL`, 선행 조건 미충족은 `BLOCKED`로 기록한다.

## 8. 단계별 로드맵 및 Go/No-Go 기준

| Milestone | 작업 | 완료 기준 |
|---|---|---|
| M0 | 저장소 및 개발 문서 초기화 | 요구사항, AGENTS.md, 빌드·검증 계획 및 이슈 작성 |
| M1 | 원본 및 포크 분석, SDK 조사 | 참조 SHA, 의존성·라이선스·API 매트릭스 및 SDK 확보 가능성 기록 |
| M2 | 최소 ARM32 앱 및 빌드 | 실제 ARM APPX 빌드, 실기기 설치 및 실행 |
| M3a | 일반 미디어 PoC | 공식 비보호 H.264/AAC 테스트 콘텐츠 재생 및 오류 로깅 |
| M3b | PlayReady PoC | Microsoft 공식 테스트 콘텐츠, 정상 DRM 초기화 및 라이선스 획득·재생 |
| M3c | Adaptive Streaming PoC | Windows RT에서 지원 가능한 보호 스트림과 MPEG-DASH 처리 가능성 확인 |
| M4 | 서비스 연동 Go/No-Go | Netflix의 허용된 클라이언트 접근, 정상적인 라이선스 발급 및 재생 가능 여부 확인 |
| M5 | 서비스 코어 | M4 통과 시에만 정상 서비스 연동 및 모델/세션 로직 구현 |
| M6 | 경량 XAML UI | 탐색, 프로필, 검색, 재생 등 MVP 기능 |
| M7 | 자막·음성 | 정상 트랙 선택 및 한국어 자막 |
| M8 | 성능·안정화 | 실기기 측정 및 병목 개선 |
| M9 | v0.1.0 | 사용 조건, 실제 지원 플랫폼, 라이선스·검증 결과를 포함한 릴리스 |

M4 이전에 정식 GUI나 서비스 코어를 대규모로 구현하지 않는다. M0/M1 조사와 M2 PoC 스켈레톤은 병행 가능하다. SDK 확보 불가, 보호 미디어 API 미지원, 정상 라이선스 불가 등의 장애물이 발생하면 실패를 은폐하거나 우회하지 않고 Go/No-Go를 갱신한다. 공식 테스트 콘텐츠를 사용하는 실험 프로젝트 자체는 별도로 유지할 수 있다.

### 8.1 최초 PoC 상세

목표: 최소 ARM32 Windows 8.1 APPX에서 PlayReady 테스트 스트림 재생 가능 여부를 판단한다.

1. 레거시 SDK의 공식 설치 방법, 지원 아키텍처, SDK 패키지 라이선스 및 배포 조건을 조사한다.
2. Windows 8.1 Store App용 최소 XAML 화면과 공식 SDK 초기화 경로를 설계한다. Windows 10 API는 쓰지 않는다.
3. 실제 SDK에서 확인된 네임스페이스, API 버전, 비동기 요청 및 오류 이벤트를 사용한다.
4. 일반 H.264/AAC 테스트 영상을 먼저 재생하여 네트워크·미디어·렌더링 문제를 분리한다.
5. Microsoft가 허용한 구형 PlayReady 호환 테스트 콘텐츠를 사용하여 DRM 초기화와 정상 라이선스 발급 및 재생을 확인한다. 공식 테스트 URL이 현재 유효한지와 장치의 TLS 지원을 사전에 확인한다.
6. 테스트 콘텐츠가 요구하는 실제 컨테이너, 전송 방식, 암호화 방식, 보안 수준, 라이선스 조건을 기록한다. DASH는 별도 검증 항목이다.
7. 사용자가 Surface RT에서 테스트하고 로그를 제공한다. 테스트 화면에는 단계별 상태와 안전한 오류 정보만 표시한다.
8. 성공 시에만 보호 스트림의 탐색, 일시정지, 재개, 연속 재생, 디코딩 및 메모리 성능을 검증한다.

**최소 합격:** ARM32 앱 설치/실행, 정상 라이선스를 받은 공식 보호 테스트 영상의 실제 화면·음성 출력. 가능한 경우 5분 이상 연속 재생 및 1회 탐색/일시정지·재개를 확인한다. 테스트 콘텐츠 길이가 짧으면 그 범위에 맞추고 기록한다.

**보류/실패:** SDK 설치 불가, ARM 라이브러리 없음, 패키징 실패, 보호 경로 초기화 실패, TLS/서버 연결 문제, 라이선스 거부, 재생 실패. 오류 원인을 구분하며 보안 정책을 우회하지 않는다.

### 8.2 초기 테스트 사례 (최소 3개)

| ID | 테스트 | 기대 결과 |
|---|---|---|
| T-001 | 정상적인 공식 비보호 H.264/AAC 테스트 영상 재생 | 화면 및 음성 출력, 재생/중지 가능, 치명적 오류 없음 |
| T-002 | 공식 PlayReady 보호 테스트 영상, 테스트 서버의 정상 라이선스 사용 | 정상 DRM 초기화 및 라이선스 발급 후 재생 성공 (실기기) |
| T-003 | 허가된 테스트 콘텐츠의 네트워크 오류 또는 공식 테스트 조건에서의 라이선스 거부 | 실패 원인을 표시하고 앱은 안전하게 복구·종료, 보호 콘텐츠 미재생, 민감 데이터 로그 미노출 |

플랫폼 독립 유닛 테스트는 별도로 모델 파싱, 상태 전환, 비밀정보 마스킹 등의 순수 로직을 다룬다. 가짜 라이선스 응답이나 DRM 모의 객체는 UI 오류 처리 등의 테스트에만 사용하며 실제 DRM 성공을 의미하지 않는다.

## 9. AGENTS.md 작성 지침

다음 내용을 저장소 루트의 `AGENTS.md`에 반영하되 실제 구현 환경과 충돌하면 근거를 문서화한다.

```markdown
# NetflixRT Agent Instructions

## Target platform (non-negotiable)
- Windows RT 8.1, ARM32 (ARMv7), Surface RT first generation (Tegra 3, 2 GB RAM).
- Do not raise the minimum OS or migrate to ARM64, Windows 10, UWP-only APIs, or modern .NET to make the build easier.
- Prefer Windows 8.1 Store App / C# / XAML and the official Windows 8.1 PlayReady SDK.
- Use C++/CX only when a verified platform requirement makes it necessary.

## Scope and security
- NetflixRT is a single-service, unofficial experimental project, not a Netflix-authorized product.
- Do not add a multi-OTT framework, Kodi, Chromium, Electron, Python runtime, Widevine, or unnecessary dependencies to the shipped app.
- Use only legitimate authentication, authorized service access and licensed protected playback paths.
- Do not bypass DRM, client authentication, device restrictions, or service access policies; do not extract content keys or secrets.
- Do not commit credentials, cookies, session tokens, license responses, private signing keys, protected content, or restricted SDK binaries.
- Respect upstream per-file licenses, SDK license terms, and third-party notices.

## Implementation rules
- Validate Windows 8.1 API availability and ARM build compatibility before using any dependency.
- Separate core logic, platform services, and media/DRM integration.
- Keep interfaces small; avoid speculative abstractions and heavy frameworks.
- Apply behavior-preserving refactoring and small reviewable changes.
- Use async I/O, cancellation, bounded caches, and safe diagnostics.
- Add tests for new pure logic, including failure cases.

## Workflow and verification
- First gate: authorized Microsoft PlayReady test content on the physical Surface RT.
- Netflix catalog/UI implementation is gated by actual authorized service playback feasibility.
- Document official references, exact upstream commit SHAs and known limitations.
- Do not claim ARM builds or RT execution based on a Linux or x64 test.
- Keep source review, host tests, ARM build, RT install, RT playback and DRM verification separate.
- Record commands run, test outcomes, blockers, assumptions and next actions in each PR.
- If the required legacy SDK is unavailable, mark BLOCKED and propose a reproducible Windows-side verification procedure instead of pretending to compile.
- Do not create accounts, publish repositories, or change hardware/OS without explicit user authorization.
```

코드 변경 시에는 Martin Fowler의 리팩토링 기법을 상황에 맞게 적용한다. 특히 `Extract Function`, `Extract Class`, `Encapsulate Variable`, `Replace Global Variable with Parameter`에 해당하는 책임 분리(정확한 기법 명칭은 사용한 카탈로그에서 확인), `Introduce Parameter Object`, `Replace Conditional with Polymorphism` 등을 필요한 경우 고려한다. 단순히 디자인 패턴을 도입하기 위해 코드 복잡도를 늘리지 않는다. PR에는 단계별 변경 이유, 실제 적용한 기법, 영향 코드, 검증 결과를 남긴다.

## 10. 공식/참조 문서

이 링크들은 이전 대화에서 확인하거나 제안한 참고 자료이다. 현재 다운로드 및 실기기 호환성까지 보증하지 않으며 Codex에서 URL과 내용을 재검증한다.

| 자료 | URL |
|---|---|
| CastagnaIT 원본 | <https://github.com/CastagnaIT/plugin.video.netflix> |
| 원본 재생 문제 및 PlayReady 논의 | <https://github.com/CastagnaIT/plugin.video.netflix/issues/1627> |
| Netflix 프로파일 소스 | <https://github.com/CastagnaIT/plugin.video.netflix/blob/master/resources/lib/services/nfsession/msl/profiles.py> |
| Netflix MSL 소스 | <https://github.com/CastagnaIT/plugin.video.netflix/tree/master/resources/lib/services/nfsession/msl> |
| Varan | <https://github.com/hamed7ir/varan> |
| Varan UXP | <https://github.com/hamed7ir/varan-uxp> |
| PlayReady Windows 8.1 Store Apps SDK | <https://marketplace.visualstudio.com/items?itemName=MicrosoftPlayReadyTeam.MicrosoftPlayReadyClientSDKforWindows81StoreApps> |
| Windows 8.1 Smooth Streaming SDK 후보 | <https://marketplace.visualstudio.com/items?itemName=Cenkd.MicrosoftSmoothStreamingClientSDKforWindows81> |
| PlayReady 앱 개발 개요 | <https://learn.microsoft.com/en-us/playready/overview/developing-applications> |
| PlayReady 테스트 콘텐츠 | <https://learn.microsoft.com/en-us/playready/advanced/testcontent/playready-test-content> |
| PlayReady 2.x 테스트 콘텐츠 | <https://learn.microsoft.com/en-us/playready/advanced/testcontent/playready-2x-test-content> |
| PlayReady 테스트 서버 | <https://learn.microsoft.com/en-us/playready/overview/test-server> |
| Windows 10 PlayReady 샘플 (참고 전용, RT 8.1 코드 아님) | <https://github.com/microsoft/Windows-universal-samples/tree/main/Samples/PlayReady> |
| AdaptiveMediaSource (Windows 10 API 확인용) | <https://learn.microsoft.com/en-us/uwp/api/windows.media.streaming.adaptive.adaptivemediasource> |
| Netflix 브라우저 요구사항 (서비스 지원 여부 확인) | <https://help.netflix.com/en/node/30081> |
| Codex Cloud 환경 문서 (이전 안내 링크) | <https://learn.chatgpt.com/docs/environments/cloud-environments> |

## 11. 남아 있는 결정 사항 및 장애물

| ID | 사항 | 상태 / 담당 |
|---|---|---|
| D-01 | GitHub 저장소 생성 여부, private/public, 초기 브랜치 | 미확인 / 사용자·Codex |
| D-02 | Codex Cloud 환경과 GitHub 접근 권한 | 미설정 또는 미확인 / 사용자·Codex |
| D-03 | VS 2013, Windows 8.1 SDK, PlayReady SDK의 실제 확보 | 미검증 / Codex 조사 및 Windows 빌드 담당 |
| D-04 | ARM APPX 서명 및 Windows RT 8.1 설치 | 미검증 / 빌드 담당·사용자 |
| D-05 | Windows RT의 PlayReady 버전, DRM 동작 및 보호 미디어 경로 | 미검증 / 실기기 |
| D-06 | Windows RT의 MPEG-DASH 지원 및 적합한 미디어 API | 미검증 / Codex 조사·실기기 |
| D-07 | Windows RT의 TLS, 인증서 및 테스트 서버 연결 | 미검증 / 실기기 |
| D-08 | Netflix의 비공식 ARM32 클라이언트 접근 허용 및 호환 라이선스 | 핵심 외부 장애물 / 서비스 정책 및 실험 결과 |
| D-09 | SDK 재배포, upstream 파일별 라이선스, 상표 | 미확정 / 개발·배포 전 검토 |
| D-10 | 제안된 메모리·성능 목표 | 미측정 / MVP 이후 실기기 측정 |

**개발 착수 판단:** PoC에 대한 Go. 실제 Netflix 클라이언트 완제품 개발에 대한 Go는 M4 성공 이후로 유보한다.

## 12. Codex Cloud 첫 작업 프롬프트 (복사하여 사용 가능)

다음은 이 문서를 업로드한 뒤 첫 Codex Cloud 작업에 사용할 수 있는 지시문이다.

```text
첨부한 NetflixRT_HANDOFF.md를 이 프로젝트의 요구사항 및 기술 조사 기준으로 사용하라.

NetflixRT는 탈옥된 Surface RT 1세대의 Windows RT 8.1에서 동작하는 경량 ARM32 네이티브 앱의 연구 프로젝트다. Windows 10이나 ARM64로 대상 OS/아키텍처를 변경하지 마라. NetflixRT만 개발하고 DisneyPlusRT 및 범용 StreamRT는 제외하라.

이번 작업은 M0~M1 및 M2/M3 PoC의 준비에 한정한다. 실제 Netflix 연동 구현은 선행하지 않는다.

1. 현재 연결된 GitHub 저장소, 브랜치, 기존 파일 및 Codex Cloud 환경을 확인하라. 기존 내용을 삭제하거나 덮어쓰지 마라.
2. 이 handoff를 근거로 AGENTS.md, README.md와 필요한 docs 문서를 작성하라. 확정 사항과 검증되지 않은 제안 및 장애물을 분리하라.
3. CastagnaIT/plugin.video.netflix와 handoff에 명시된 포크의 공개 소스를 조사하고 실제 참조한 commit SHA, 파일별 SPDX, 구조 및 의존성을 기록하라. 코드의 정상적인 재사용 범위만 평가하라.
4. Windows 8.1용 PlayReady SDK의 공식 확보 방법, ARM 지원, 앱 프로젝트 형식, 필요한 IDE/MSBuild, 재배포 조건을 조사하라. Windows 10용 API와 혼동하지 마라.
5. Windows RT 8.1의 일반 미디어 및 DRM 보호 스트림 재생 가능 경로를 검토하고 MPEG-DASH 처리와 Smooth Streaming 지원을 별도로 평가하라.
6. Microsoft 공식 테스트 콘텐츠만 사용하는 최소 PlayReady PoC의 설계, 테스트 절차, 오류 분류 및 합격 기준을 준비하라. 확인 가능한 API로만 스켈레톤을 작성하고, 검증하지 못한 API를 추측하여 동작 코드인 것처럼 작성하지 마라.
7. 현재 Codex 환경에서 실제 Windows SDK 빌드를 할 수 없는 경우 BLOCKED/NOT_RUN으로 명시하고 별도 Windows x64 VM에서 수행할 재현 가능한 절차를 제공하라. Linux/x64 테스트 성공을 ARM32 실기기 성공으로 표현하지 마라.
8. 적법하게 허가된 DRM 및 보호된 미디어 경로만 이용하라. DRM·장치 인증·접근 정책의 우회, 콘텐츠 키나 비밀정보 추출, 계정 데이터 저장을 구현하지 마라.
9. 변경사항을 작은 리뷰 가능 단위로 정리하라. 실제로 실행한 명령과 테스트 결과, 남은 장애물, 설계 결정 및 다음 단계의 Go/No-Go 판단을 보고하라. 새로운 리포지토리 공개, 외부 계정 생성, OS 변경은 별도 승인 없이 수행하지 마라.

첫 작업의 성공은 계획과 레거시 빌드/PoC 검증 절차를 재현 가능하게 만드는 것이다. 실기기 및 정상 서비스 라이선스가 검증되기 전까지 Netflix 재생 가능 여부를 확정하지 마라.
```

---

## 최종 이관 메모

이전 ChatGPT 대화에서 결정한 핵심은 **Windows RT 8.1, ARM32, Surface RT 1세대, 경량 네이티브 앱, 서비스별 독립 프로젝트, Codex Cloud 중심 개발**이다. CastagnaIT와 PlayReady의 결합은 연구 가설이며 실증된 해결책이 아니다. 앱의 UI나 네트워크 로직보다 먼저 공식 DRM 테스트 영상의 실기기 재생을 검증하고, 정상적인 Netflix 서비스 연동이 허용되는지를 별도의 게이트로 판단한다.
