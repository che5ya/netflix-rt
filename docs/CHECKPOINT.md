# 작업 재개 체크포인트

2026-12-04 KST. 사용자 승인에 따라 **GitHub Windows 클라우드에서 실제 ARM APPX 빌드**를 진행 중이다. 과거 [초기 보고](reports/2026-12-04.md)는 당시 상태이며 이 체크포인트와 최신 CI 증거를 우선한다.

## 현재 실행

- ARM 빌드 run **47298183481**, 소스 `2984b17fb60ceb1a6f5e206c82caf29c47dcfbca`:
  https://github.com/che5ya/NetflixRT/actions/runs/47298183481
- 첫 run `47297519976`은 공식 ISO 다운로드 단계에서 중단되어 앱 컴파일은 NOT_RUN이다. 다운로드 HTTP/exit 진단과 bounded retry를 보강해 위 run으로 재시도했다.
- `arm-build.yml`의 스크립트 문법 검사는 통과했다. 도구 설치 단계 실행 중이며 ARM 컴파일/서명은 아직 결과 대기다. 재개 시 먼저 실제 run 상태를 확인하고 중복 설치를 시작하지 않는다.
- 작업은 최대 45분, Windows 기본 실행기 하나다. 새로운 유료 VM이나 자체 실행기를 만들지 않았다. 실제 Billing 잔여량은 미확인이다.

## 완료한 근거

- 비공개 `che5ya/NetflixRT`의 main에 소스와 워크플로를 push했다. 기존 GitHub 연결로 API·push·Actions dispatch가 동작한다. 가시성 변경·계정 생성·추가 secret 없음.
- VS 2013 Community Update 5 설치 검증 **성공**: run `47293092162`, 소스 `83b0db3`. Microsoft 공식 ISO의 SHA-256 및 설치 파일 서명을 확인했고 설치 exit 0, 재부팅 없음, MSBuild12/8.1 XAML/WinMD/MakeAppx/SignTool 존재 확인. `docs/research/windows-toolchain-inspection.json`.
- GitHub 실행기는 일회성이므로 성공한 설치 run의 머신은 다음 빌드에서 재사용되지 않는다. ARM 빌드 workflow는 설치와 실제 빌드를 같은 job에서 수행한다.
- 공식 Windows 8.1 샘플 프로젝트/manifest를 검사한 뒤 최소 C#5 ARM 프로젝트·App.xaml·manifest·자체 생성 아이콘을 작성했다. 근거는 `docs/research/legacy-project-reference.md`. 현대 .NET/Win10 API는 앱에 넣지 않았다.
- 순수 로직 호스트 검사 **14 passed / 0 failed**. 소스 `36aec86`의 GitHub host run `47297519705`도 성공했다. WinRT는 host project에서 제외했다.
- 공식 PlayReady 2.11.2154.0 VSIX의 SHA-256·ARM framework APPX·SDKManifest·76개 WinMD 타입·동봉 EULA를 검사했다. `docs/research/playready-sdk-inspection.json`, `docs/PLAYREADY_RESEARCH.md`. SDK 어댑터 미구현, framework 재배포 권리 미확정. 이번 비보호 APPX에 SDK를 넣지 않는다.

## 앱과 다음 게이트

- `samples/PlayReadyPoC`: 파일 선택·MediaElement·상태·허용된 오류 코드만 표시. 보호 버튼은 예상대로 `Blocked/MissingSdk`다.
- `scripts/Build-ArmAppx.ps1`: MSBuild12 ARM 빌드 → MakeAppx 검사 → manifest ARM/OS/의존성·PE ARMNT → 일회성 자체 서명·SignTool 검증. 모든 검사 통과한 경우만 APPX·공개 CER·체크섬·보고를 업로드한다. 개인키 내보내기 없음.
- 설치/미디어/DRM/Netflix 실기기 결과는 NOT_RUN이다. RT 직접 제어 수단은 없다. 사용자가 artifact를 받아 시험할 수 있도록 `docs/RT_QUICKSTART.md`를 작성했다. 개발자 라이선스/사이드로딩 자격이 자동으로 생기는 것은 아니다.
- M4 이전 Netflix 서비스/UI 구현 금지. 비보호 실기기 T-001 다음에 PlayReady 어댑터와 정상 보호 테스트로 진행한다.

## Cloud와 재개

- `/workspace/NetflixRT`의 기존 checkout main을 사용한다. 사용자 PC와 별도인 Linux Cloud. 사용자 PC 재시작은 GitHub의 이미 시작한 작업을 중단하지 않지만, 이 대화의 세션 지속/환경 복원 자체는 보장하지 않는다.
- 사용자가 게시한 Cloud 환경에 다시 연결했고 기존 소스·host SDK·Microsoft 문서 접근을 확인했다.
- host-only SDK 8.0.428은 `/workspace/.tools/dotnet`. `PATH=/workspace/.tools/dotnet:$PATH bash scripts/test-host.sh`. sandbox named mutex 제한 시 승인된 실행 흐름으로 동일 명령만 재시도한다.
- `/tmp/netflixrt-research`는 임시 공식 소스 checkout이다. 정확한 SHA와 파일 inventory는 `docs/research`에 있다. 중요한 상태를 /tmp에만 남기지 않는다.
- GitHub 로그/아티팩트의 별도 전달 호스트는 Cloud에서 403이 관찰됐다. 사용자 GitHub 웹 다운로드와 작업 실행은 별개다. safe JSON을 Check annotations에서도 읽을 수 있게 제공한다. `Legacy toolchain NNN/NNN`, `ARM build NNN/NNN`을 순서대로 합쳐 파싱한다. 한 step 주석 제한을 고려해 조각 크기는 2800자다. 오래된 gh는 `--slurp` 미지원이며 `--paginate` 결과는 복수 JSON 배열일 수 있다.
- 첫 파티 라이선스는 미확정(MIT 후보). SDK binary·테스트 media·개인 서명키를 저장소에 커밋하지 않는다. 생성 APPX는 Actions private artifact로만 전달한다.

재개 순서: AGENTS.md → 이 문서 → `git status --short` → 위 run 실제 상태 → Check annotations/보고서. 실패 시 해당 단계와 compiler diagnostics를 읽고 Windows 8.1 범위에서 고친다. 성공 시 정확한 소스/해시/아티팩트 링크와 미검증 기기 범위를 문서에 반영하고 사용자에게 전달한다.
