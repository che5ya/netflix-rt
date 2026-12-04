# 현재 PC에서의 빌드 준비

사용자는 PC를 사용할 의향이 있으나 레거시 SDK는 미설치 상태다. 이 세션에서 조작 가능한 것은 Linux Cloud뿐이다. **다음 Windows 절차는 제공했지만 실행하지 않았다.** 사용자 PC가 Windows x64가 아니면 Windows x64 PC/VM이 먼저 필요하다. 현대 Windows에서 VS 2013의 설치·정상 작동 여부도 실제 확인 대상이다.

## 1. 변경 없는 사전 점검

새 checkout 또는 전달받은 소스를 열고 Windows PowerShell 3+에서:

```powershell
cd C:\path\to\NetflixRT
.\scripts\Test-LegacyPrerequisites.ps1
```

종료 2는 기본 도구 미충족, 0은 기본 도구 경로 존재만 뜻한다. SDK 설치·ARM 지원·DRM·서명 적격성을 합격 판정하지 않는다. 표준 설치 경로 기준이므로 custom 설치는 수동 확인한다. 출력에는 SDK 이름/버전과 존재 여부만 포함되며 계정·환경 변수 값·인증서 개인키를 읽지 않는다. Cloud에서는 이 PowerShell 스크립트를 실행하지 않았으므로 `SOURCE_REVIEWED / NOT_RUN`이다.

## 2. 도구 확보와 증거

1. Microsoft의 [이전 Visual Studio 다운로드](https://visualstudio.microsoft.com/vs/older-downloads/)에서 VS 2013 Update 5의 적법한 접근/라이선스를 확인한다. 다운로드 링크·현 PC 호환성은 미검증이다. 임의 mirror, 공유 product key, 검증 해제는 사용하지 않는다.
2. VS 2013 Windows Store C#/XAML 도구, Windows 8.1 SDK 및 MSBuild 12.0을 설치한다. Windows SDK archive는 [공식 다운로드 안내](https://developer.microsoft.com/windows/downloads/sdk-archive/)에서 확인하되 최신 Windows SDK만 설치해서 대체하지 않는다. 설치 옵션과 ARM 구성요소를 기록한다.
3. [PlayReady 조사 문서](PLAYREADY_RESEARCH.md)의 Windows 8.1 전용 공식 SDK를 확보한다. 다운로드가 막히거나 ARM이 없으면 BLOCKED로 남긴다. 설치 파일은 저장소에 넣지 않는다.
4. 설치 파일의 `Get-AuthenticodeSignature` 결과, 제품/버전, SHA-256, 출처 URL, 설치 시간, EULA/REDIST 내용을 내부 기록한다. 서명 불일치나 미확인 출처는 설치하지 않는다. 전체 로컬 경로나 계정 정보는 공유 보고서에서 제거한다.
5. SDKManifest.xml과 WinMD, ARM runtime/dependency 파일을 확인하고 공식 샘플의 SDKReference 이름/버전 및 요청/완료 처리 API를 기록한다. OS 내장 클라이언트 설명만으로 SDK ARM 지원/재배포 허용을 확정하지 않는다.

빌드 PC에 Python이나 .NET 8을 설치할 필요는 없다. 호스트 테스트와 레거시 앱 빌드는 독립적이다. 지원 종료 도구를 현 PC에 설치하기 부적절하거나 설치가 지원되지 않으면 별도 격리 VM을 사용한다. 사용자 PC를 자동 변경하거나 원격 설치하는 기능은 이 저장소에 없다.

## 3. 실제 SDK 확인 후 일반 미디어 프로젝트 생성

이 단계 전에는 앱 `.sln`/`.csproj`를 만들어 ARM 호환으로 제시하지 않는다.

1. VS 2013에서 **Windows 8.1 / Windows Store / C# Blank App** 템플릿을 확인한다. Windows Phone, UWP 또는 Desktop 템플릿은 대상이 아니다.
2. 새 프로젝트 이름을 `NetflixRT.Poc.Sample`로 지정한다. 기존 프로젝트에 덮어쓰지 않는다. 생성된 프로젝트의 `TargetPlatformVersion=8.1`, `AppContainerExe`, v12 XAML targets를 확인한다.
3. 새 템플릿의 빈 MainPage를 `samples/PlayReadyPoC/MainPage.xaml*`로 교체하고 `Logic/*.cs`를 컴파일 항목으로 추가한다. namespace/x:Class는 `NetflixRT.Poc.Sample.MainPage`로 일치시킨다. App.xaml/App.xaml.cs 및 manifest/assets는 실제 템플릿에서 생성한 것을 사용한다. 자동 생성된 서명 개인키는 커밋하지 않는다.
4. Configuration Manager에서 ARM을 선택하고 ARM용 참조/프로젝트 설정을 확인한다. 초기 clear local file 검증에는 인터넷 capability가 필요 없다. 향후 원격 테스트를 추가할 때만 `internetClient`를 선언한다.
5. 실제 SDK reference API로 모든 타입/메서드/이벤트를 컴파일 확인한다. 소스 초안의 API 불일치가 있으면 최소 호환 API로 수정한다. Windows 10 SDK를 추가하여 해결하지 않는다.

VS 2013 Developer Command Prompt 또는 검증된 PowerShell에서, 실제 생성 경로를 지정하여:

```powershell
$project = 'C:\work\NetflixRT.Poc.Sample\NetflixRT.Poc.Sample.csproj'
$msbuild = "${env:ProgramFiles(x86)}\MSBuild\12.0\Bin\MSBuild.exe"
& $msbuild $project /t:Build /p:Configuration=Debug /p:Platform=ARM /m:2 /verbosity:minimal
if ($LASTEXITCODE -ne 0) { throw 'ARM build failed' }
```

이 명령은 **설치된 SDK로 생성·확인한 프로젝트**에만 적용한다. `/m:2`부터 시작하여 작은 PoC에 불필요한 병렬 빌드를 피한다. 0 exit만으로 APPX 생성/아키텍처 검증을 대신하지 않는다.

## 4. APPX 서명·설치

- VS 패키지 생성 기능으로 ARM 패키지를 만들고 생성 위치/시간을 확인한다. manifest의 대상 OS와 ARM, 실제 PE/패키지 아키텍처, 의존 패키지 버전/아키텍처, 게시자 일치, 유효한 서명을 확인한다.
- 적법한 signing certificate 및 RT 8.1 개발자 라이선스/사이드로딩 자격을 별도 확인한다. 탈옥이 이를 충족한다고 가정하지 않는다. private key나 PFX를 공유하지 않는다.
- 설치된 Windows 8.1 SDK의 SignTool/MakeAppx로 해당 패키지를 검사한다. 패키지 생성/검사 명령과 exit code, SHA-256을 [보고서](templates/DEVICE_REPORT.md)에 남긴다.
- `Get-FileHash -Algorithm SHA256`은 PowerShell 4+에서 사용할 수 있다. 그보다 오래된 호스트는 신뢰할 수 있는 SHA-256 도구를 사용하고 도구 버전을 기록한다.
- Surface RT에서는 적법한 기존 배포 절차를 따른다. 자동 sideload/인증서 trust 변경·개발자 라이선스 변경 스크립트는 제공하지 않는다. 사용자 확인 없이 기기 상태를 바꾸지 않는다.
- 앱 실행만 성공하면 `RT_INSTALL_VERIFIED`까지만 기록한다. T-001, T-002, T-003은 별도다.

## 5. 보호 재생 연결

일반 미디어가 통과하고 SDK ARM/라이선스 조건이 확인된 뒤 공식 SDK 샘플의 정상 초기화/요청 처리 경로를 연결한다. 단일 기능 단위로 commit하고 출처·SDK 버전을 기록한다. Smooth Streaming도 필요한 경우에만 별도 확인한다. 보호 재생 버튼의 `MissingSdk` 표시를 제거하는 것은 실제 구현·컴파일·오류 경로가 준비된 뒤다.

## Cloud 호스트 검증

```sh
python3 scripts/install-host-tools.py --destination /workspace/.tools/dotnet
PATH=/workspace/.tools/dotnet:$PATH bash scripts/test-host.sh
```

SDK 다운로드는 Microsoft 공식 release metadata에 실린 SHA-512를 `scripts/host-sdk.json`에 고정한다. Python 3.12+, Linux x64가 필요하고 TLS/체크섬 검증을 유지한다. 외부 NuGet 패키지는 없다. 이 Cloud의 sandbox는 NuGet named mutex 생성을 막아 처음 실패했으며 승인된 외부 실행에서 14개 테스트가 통과했다. 동일 오류가 재발하면 실행 도구의 승인 흐름으로 해당 테스트 명령만 재시도한다. OS 보호 설정이나 검증을 끄지 않는다.
