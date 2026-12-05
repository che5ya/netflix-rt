# 요구사항

근거: [사용자 제공 핸드오프](HANDOFF.md), 2026-12-04 KST. 이번 구현 범위는 M0/M1, M2/M3 준비다.

## 최신 변경 — 2026-12-05

사용자는 ARM32 Windows 데스크톱 EXE를 필수로 지정했다. 이 결정이 아래 원본의 C#/XAML Store App 제안을 대체한다. APPX/AppContainer 빌드는 중단한다. 기존 Store SDK 보호 경로는 desktop에서 다시 입증해야 한다. 상세 기준은 [DESKTOP_BUILD](DESKTOP_BUILD.md).

## 확정 조건

- Windows RT 8.1, ARM32/ARMv7, Surface RT 1세대 Tegra 3 / 2 GB / 1366×768.
- 사용자가 보유한 탈옥 기기 상태를 전제로 조사하되 초기화·OS 교체·DRM 상태 변경은 하지 않는다.
- 경량 네이티브 앱. NetflixRT만 개발한다. DisneyPlusRT와 범용 StreamRT는 별개다.
- 정상 인증, 허가된 접근과 라이선스, OS의 보호 미디어 경로만 사용한다.
- 첫 합격 기준은 공식 보호 테스트 콘텐츠의 실제 화면·음성 출력이다. Netflix 호환성은 별도다.
- 현재 사용자 PC에는 레거시 SDK가 없다. 이후 사용자가 승인한 기본 경로는 GitHub Actions의 Windows 클라우드 빌드다. Codex의 Linux Cloud에서 소스를 작성하고 GitHub Windows 실행기에서 빌드하며, 사용자 PC 개발 환경은 필수가 아니다.

## 우선 설계 / 아직 확정되지 않은 제안

| 항목 | 제안 | 입증할 것 |
|---|---|---|
| 앱 | Windows 8.1 Store App, C# 5/XAML | 실제 8.1 SDK·공식 프로젝트 구조·API·ARM APPX |
| 빌드 | VS 2013 Update 5, MSBuild 12, Windows 8.1 SDK | GitHub Windows 설치 검증 완료, 실제 ARM 컴파일·패키지 검사 |
| DRM | Windows 8.1용 PlayReady Client SDK | 정식 배포본·ARM·EULA·보호 경로 |
| 적응형 재생 | Smooth Streaming 조사 후 DASH 별도 평가 | 공식 SDK·보호 전달 경로 |
| 라이선스 | MIT 후보 | 저작권자 결정 및 제3자 조건 |
| 메모리 | 대기 80 MB / 재생 200 MB 이하 | 앱과 미디어/시스템 메모리 구분 측정 |
| 패키지·시작 | 20 MB / 초기 화면 3초 이하 | SDK 별도 의존 크기·실기기 측정 |
| 영상 | H.264/AAC, 480p 우선, 이후 720p 24~30 FPS | 서버 제공·클라이언트 권리·디코딩 능력 |

최신 .NET/Win10 API, 브라우저 엔진, Kodi, Widevine, Python, FFmpeg, DB 서버는 앱에 포함하지 않는다. 호스트 분석/테스트 도구는 앱 배포와 분리한다. M4 전에는 Netflix 계정·세션 데이터를 수집하지 않는다.

초기 범위 밖: 오프라인 다운로드, 1080p/4K, HDR/Atmos, 광고형·라이브 처리, ARM64, Windows RT 8.0/Windows 10. 서비스의 필수 기능을 생략하여 접근하는 방식은 채택하지 않는다.
