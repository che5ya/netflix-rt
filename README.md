# NetflixRT

Surface RT 1세대의 **Windows RT 8.1 / ARM32**에서 경량 네이티브 미디어 앱의 가능성을 검증하는 연구 프로젝트다. Netflix 공식 제품이나 제휴 앱이 아니다.

현재 범위는 **M0/M1과 M2/M3 PoC 준비**다. 첫 목표는 Microsoft 공식 테스트 콘텐츠의 정상 PlayReady 재생이며, Netflix 로그인·목록·서비스 재생은 구현하지 않았다. Windows 10/ARM64로 대상을 변경하지 않는다.

## 현재 결과

| 항목 | 상태 |
|---|---|
| 요구사항·로드맵·공개 참조 소스 조사 | 작성, 정확한 SHA 및 파일별 조사 기록 포함 |
| C# 5 상태/진단 로직 | `HOST_TESTED`: Linux 호스트 테스트 14개 통과 |
| 일반 미디어 XAML/WinRT 화면 | Windows 8.1 ARM 컴파일 출력·APPX 생성 로그 확인 |
| PlayReady SDK 확보·ARM 구성 | 공식 2.11.2154.0 체크섬·ARM 파일·WinMD·동봉 EULA 검사 완료. 앱 연결 및 재배포 권리 미확정 |
| Windows 8.1 빌드 도구 | GitHub Windows 2022에서 VS 2013 설치·8.1 targets 검증 성공, 재부팅 불필요 |
| ARM APPX 최종 검증·전달 | `BLOCKED`: 생성 후 후처리 단계가 종료되지 않아 실행 취소. 다운로드용 APPX 업로드 없음 |
| Surface RT 설치·미디어·DRM | `NOT_RUN`, 실기기 결과 없음 |
| Netflix 서비스 허용·라이선스·재생 | `NOT_RUN`, M4 이후 별도 판단 |

[ARM 빌드](https://github.com/che5ya/NetflixRT/actions/runs/47298183481)는 후처리 지연으로 취소됐고 **사용자 요청에 따라 작업을 중단했다**. 진단 자료만 업로드됐으며, 최종 검증된 APPX는 아직 전달하지 못했다. 다음 실행용 후처리 보완은 저장했지만 재실행하지 않았다. 호스트 테스트나 ARM 빌드 성공은 Windows RT 설치·재생 성공을 뜻하지 않는다.

## 시작

**로컬 개발 환경은 필수가 아니다.** GitHub Actions의 **Build Windows RT 8.1 ARM media diagnostic**을 수동 실행하면 Windows 도구 설치부터 빌드·검사·테스트 서명·아티팩트 업로드까지 처리한다. 별도 VM이나 secret을 추가하지 않는다. 도구 설치 검증은 약 21분 걸렸으며 매번 일회성 실행기를 새로 구성한다.

로컬 Windows에서 대체 빌드를 하려면 먼저 SDK 설치나 시스템 변경을 하지 않는 사전 점검을 실행한다.

```powershell
cd C:\path\to\NetflixRT
.\scripts\Test-LegacyPrerequisites.ps1
```

현재 PowerShell 실행 정책이 스크립트를 막으면 조직/PC의 허용 절차를 따른다. 이 저장소는 정책을 자동 변경하지 않는다. 자세한 내용은 [빌드 가이드](docs/BUILD_GUIDE.md), [RT 시험 안내](docs/RT_QUICKSTART.md), [실기기 테스트 계획](docs/TEST_PLAN.md)에 있다.

Linux x64 호스트 테스트는 Python 3.12+와 다운로드 접근이 있는 환경에서:

```sh
python3 scripts/install-host-tools.py
PATH="$PWD/.tools/dotnet:$PATH" bash scripts/test-host.sh
```

정확한 .NET SDK 버전은 `global.json`에 고정되어 있다. 최신 .NET은 **호스트 테스트 전용**이며 앱 의존성이 아니다. 테스트는 외부 NuGet 패키지 없이 실행된다. GitHub Windows 사전 점검은 실제 실행했다. 최신 결과는 [Actions](https://github.com/che5ya/NetflixRT/actions)에서 확인한다.

## 자료

- [확정 요구사항 / 미검증 제안](docs/REQUIREMENTS.md)
- [아키텍처와 PoC 범위](docs/ARCHITECTURE.md)
- [원본·포크·라이선스 조사](docs/UPSTREAM_ANALYSIS.md)
- [PlayReady SDK·테스트 콘텐츠 조사](docs/PLAYREADY_RESEARCH.md)
- [호환성 및 검증 등급](docs/COMPATIBILITY.md)
- [로드맵과 후속 작업](docs/ROADMAP.md)
- [이번 작업의 검증 보고](docs/reports/2026-12-04.md)
- [중단 후 재개 체크포인트](docs/CHECKPOINT.md)
- [사용자 제공 핸드오프 원본](docs/HANDOFF.md) — 요구사항·연구 가설이며 검증 결과가 아니다.

라이선스 및 재사용 상태는 [NOTICE](NOTICE)를 참고한다.
