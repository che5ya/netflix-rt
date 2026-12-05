# Windows RT 8.1 클라우드 빌드

> **2026-12-05 전환:** 아래 Store/APPX 내용은 과거 기록이다. 현재 배포 대상은 ARM32 desktop EXE이며 [데스크톱 빌드](DESKTOP_BUILD.md)와 [실행 안내](DESKTOP_QUICKSTART.md)를 우선한다. Store PlayReady SDK의 desktop 사용 가능성은 입증되지 않았다.

기본 경로는 **GitHub Actions의 Windows 실행기**다. 로컬 Windows 개발 환경, 별도 VM, 새 계정이나 추가 secret은 필요하지 않다. 개인 PC 전원을 꺼도 이미 시작한 Actions 작업은 GitHub에서 진행된다. 이 대화의 연결/자동 후속 작업 지속은 별개이며, 중단 후에는 `CHECKPOINT.md`와 실제 run 상태를 확인한다.

## 자동 빌드

Actions → **Build Windows RT 8.1 ARM media diagnostic** → **Run workflow** → `main`을 선택한다. 또는 저장소 접근 권한이 있는 GitHub CLI에서:

```sh
gh workflow run arm-build.yml --ref main
```

수동 실행만 허용하며 동시 레거시 도구 작업은 하나로 제한한다. `windows-2022` 표준 실행기, 작업 한도 45분이다. 첫 도구 설치 검증은 약 21분 걸렸다. 실행기는 매 작업 뒤 폐기되므로 다음 빌드에는 도구를 다시 설치한다.

1. PowerShell 스크립트 문법을 확인한다.
2. Microsoft 공식 VS 2013 Community Update 5 ISO를 다운로드하고 고정 SHA-256 및 Microsoft 설치 파일 서명을 확인한다. Windows 8.1 도구를 오프라인 설치하며 재부팅이 필요하면 빌드를 진행하지 않는다.
3. MSBuild 12, v12 XAML C# targets, Windows 8.1 WinMD, MakeAppx, SignTool을 확인한다.
4. `samples/PlayReadyPoC/NetflixRT.Poc.Sample.csproj`를 Release/ARM으로 빌드한다. Windows 10/UWP/.NET 8 참조를 앱에 넣지 않는다.
5. 패키지 manifest의 ARM·OS 6.3.0·게시자·외부 framework 의존성, 실행 파일 PE machine ARMNT(0x01C4)를 검사한다.
6. 일회성 개발용 자체 서명 인증서를 실행기 안에서 만들고 Windows 8.1 SignTool로 서명·검증한다. 검증용 인증서 신뢰 변경도 일회성 실행기 안에서만 수행한다. 개인키는 내보내지 않는다.
7. 모든 검사 통과 시 APPX·공개 CER·SHA-256·빌드 보고·RT 시험 안내를 아티팩트로 올린다. 결과는 7일, 빌드 증거는 3일 보관한다. SDK 바이너리와 테스트 영상은 포함하지 않는다.

자체 서명 검증 성공은 RT의 인증서 신뢰, 개발자 라이선스/사이드로딩 자격 또는 실제 설치 성공을 뜻하지 않는다. [RT 시험 안내](RT_QUICKSTART.md)를 따른다. 앱은 비보호 로컬 MP4 진단용이며 Netflix/PlayReady 재생은 미구현이다.

## 검증 근거

- [VS 2013 설치 검증 run](https://github.com/che5ya/NetflixRT/actions/runs/47293092162): 설치 exit 0, 재부팅 없음, 8.1 도구 검사 성공.
- [도구 설치 보고](research/windows-toolchain-inspection.json): 정확한 공식 URL, ISO 크기와 SHA-256, Microsoft 서명, 설치 결과.
- [프로젝트 기준](research/legacy-project-reference.md): 실제 도구 설치 이후, 공식 Windows 8.1 샘플의 legacy 프로젝트/manifest 구조를 검사해 작성했다.
- [첫 ARM 빌드 run](https://github.com/che5ya/NetflixRT/actions/runs/47298183481): ARM 출력과 APPX 생성 로그는 확인했으나 후처리 지연으로 취소했다. 최종 검증된 APPX는 업로드되지 않았다. 자세한 상태는 `CHECKPOINT.md`를 따른다.
- [PlayReady SDK 조사](PLAYREADY_RESEARCH.md): ARM framework 파일과 메타데이터·EULA 검사까지 완료. 이번 비보호 앱은 이 SDK를 참조하거나 재배포하지 않는다.

일반적인 GitHub 플랜의 포함 사용량 안에서 시도하는 경로다. 실제 잔여 사용량/청구액은 계정 Billing에서 확인해야 하며, 이 세션에서 0원 청구를 확인한 것은 아니다. 별도 유료 VM·고사양 실행기·스토리지는 생성하지 않는다.

## 로컬 Windows 대안

로컬 개발은 선택 사항이다. 이미 적법하게 설치된 VS 2013/Windows 8.1 도구가 있는 Windows x64 PC에서 읽기 전용 점검을 먼저 실행한다.

```powershell
.\scripts\Test-LegacyPrerequisites.ps1
```

종료 2는 기본 경로의 도구 누락, 0은 존재 확인을 뜻한다. SDK 설치·API 호출·ARM 빌드·기기 서명 자격을 대신 검증하지 않는다. 이 스크립트는 GitHub Windows에서 실제 실행했으며 사용자 PC에서는 실행하지 않았다. PC 실행 정책이 막으면 그 PC의 허용 절차를 따른다.

컴파일 명령:

```powershell
$msbuild = "${env:ProgramFiles(x86)}\MSBuild\12.0\Bin\MSBuild.exe"
& $msbuild .\samples\PlayReadyPoC\NetflixRT.Poc.Sample.csproj /t:Rebuild /p:Configuration=Release /p:Platform=ARM /p:AppxPackageSigningEnabled=false /m:2 /verbosity:minimal
if ($LASTEXITCODE -ne 0) { throw 'ARM build failed' }
```

서명과 배포는 별도다. CI용 `Install-LegacyToolchain.ps1`/`Build-ArmAppx.ps1`은 일회성 실행기 경로와 인증서 저장소를 사용하므로 사용자 PC에서 그대로 실행하는 도구로 안내하지 않는다. 임의 mirror, 공유 제품키, OS/서명 검증 해제를 사용하지 않는다.

## 호스트 로직 검사

```sh
python3 scripts/install-host-tools.py --destination /workspace/.tools/dotnet
PATH=/workspace/.tools/dotnet:$PATH bash scripts/test-host.sh
```

Python 3.12+, Linux x64, 공식 Microsoft 다운로드 접근이 필요하다. .NET 8.0.428은 순수 C# 5 로직 테스트 전용이며 앱에 포함되지 않는다. 고정 SHA-512를 검증하며 외부 NuGet 패키지는 없다. Cloud sandbox의 named mutex 제한 때문에 테스트가 실패하면 실행 도구의 승인 흐름으로 해당 명령만 재시도한다. OS 보호나 다운로드 검증은 끄지 않는다.

## 현재 중단 상태

2026-12-04 18:05 KST에 run `47298183481`을 취소했다. 설치는 16분 49초에 성공했고, 이후 통합 빌드/서명 단계가 17분 이상 끝나지 않았다. 사용자 제공 로그에는 ARM EXE 및 APPX 생성 성공이 있다. 마지막 도구 설치 요약의 `ARM APPX: NOT_RUN`은 그 설치 단계의 범위이며 이후 패키지 생성 로그와 구분한다. 취소 오류를 컴파일 오류로 취급하지 않는다.

다음 실행용 소스에는 `/nr:false`, 일회성 CI 실행기의 `LocalMachine` 인증서 저장소 사용, 단계별 진행 JSON, 빌드/서명 step 8분 한도를 추가했다. 이는 프로세스 종료 대기와 무인 인증서 확인창 가능성을 줄이기 위한 수정이며 **원인 확정 또는 Windows 재검증 완료가 아니다**. 사용자 중단 요청에 따라 새 빌드는 시작하지 않았다.
