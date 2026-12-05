# 작업 중단 / 재개 체크포인트

**2026-12-04 KST: 사용자가 회식으로 PC를 끄며 작업 중단을 요청했다. 작업을 중단했고 새 빌드를 시작하지 않는다.** 다음 작업은 사용자의 재개 요청 후에 한다.

## 마지막 실행과 결과

- run **47298183481**, source **2984b17fb60ceb1a6f5e206c82caf29c47dcfbca**:
  https://github.com/che5ya/NetflixRT/actions/runs/47298183481
- 18:05:20 KST 종료, conclusion `cancelled`. 에이전트가 연결된 사용자 GitHub 권한으로 취소했다. UI의 “canceled by @che5ya”는 이 요청을 표시한다.
- VS 2013 Community Update 5 / Windows 8.1 설치: **성공**, 16분 49초, 공식 ISO SHA-256·Microsoft 서명 검증, exit 0, 재부팅 없음, MSBuild12/XAML targets/WinMD/MakeAppx/SignTool 확인.
- 사용자가 붙여준 라이브 로그와 스크린샷에 ARM EXE, ARM APPX, appxsym, appxupload 출력 및 **Your package has been successfully created.**가 있다. WinRT 컴파일과 패키지 생성은 관찰됐다.
- 통합 compile/inspect/sign 단계는 17분 26초 후 취소됐다. 최종 보고 JSON과 검증된 APPX 아티팩트는 없다. **ARM_BUILD_VERIFIED를 PASS로 올리지 않는다.** 실제 지연 위치/원인은 미확정이다.
- 마지막 summary의 `ARM APPX: NOT_RUN`은 **설치 단계가 작성한 요약**이며, 이후 생성 로그를 부정하지 않는다. 취소 관련 오류 3개는 컴파일 오류가 아니다. Node.js 20 경고는 checkout/upload action 호환성 안내이며 이번 정체의 원인으로 확인되지 않았다.
- 진단 아티팩트 업로드 성공: `ARM-build-evidence-47298183481`, ID **15825293268**, 3,884 bytes, 보관 3일. APPX 전달 아티팩트는 스킵됐다.
- 증거: `docs/research/arm-build-attempt.json`, `windows-toolchain-arm-run.json`. 전체 원격 로그/ZIP 내용은 Cloud 전달 호스트 차단 때문에 읽지 못했다.

## 저장한 후속 수정 (Windows 재실행 안 함)

- MSBuild `/nr:false`: 작업 프로세스 재사용/출력 종료 대기 가능성 제거.
- CI 인증서 신뢰를 `CurrentUser\Root`에서 상승 권한의 일회성 실행기 `LocalMachine\Root`로 변경: 사용자 루트 저장소 확인창 가능성 회피. 사용자 RT/PC에서 실행하는 스크립트가 아니다.
- 단계별 진행 메시지·JSON을 즉시 기록하고 build/sign step에 8분 timeout을 추가했다.
- 위 변경은 예방/진단 보완이며 **정확한 원인을 확인해 해결했다고 주장하지 않는다**. 로컬 diff/YAML 구조만 점검했고 새 Windows job은 실행하지 않았다.
- 최종 정리 commit에는 `[skip ci]`를 사용해 추가 자동 작업을 만들지 않는다.

## 재개 시

1. 이 문서와 AGENTS.md를 읽고 `git status --short`, 실제 GitHub 가시성/실행 중 작업을 확인한다. 사용자는 저장소를 직접 public으로 바꾸겠다고 밝혔다. 에이전트는 가시성을 바꾸지 않았다.
2. 진단 아티팩트가 남아 있으면 msbuild/makeappx/sign/verify 로그의 존재와 마지막 줄부터 확인한다. `results-receiver.actions.githubusercontent.com` 및 GitHub artifact의 실제 Azure 전달 호스트가 현재 Cloud 네트워크에서 차단돼 있다. 사용자의 텍스트 로그는 별도 관찰 근거다. 네트워크 검증을 우회하지 않는다.
3. 사용자가 재개를 요청한 뒤 수정된 `arm-build.yml`을 한 번 실행한다. VS 설치는 다시 필요하다(일회성 실행기). 필요하면 사전에 단계별 출력/서명 처리 구조를 추가 검토한다.
4. 최종 package/PE ARM/OS/의존성/서명 검사 및 업로드를 통과한 경우에만 APPX·공개 CER·SHA-256을 전달한다. 생성된 파일만으로 검증 성공을 주장하지 않는다.
5. 실제 Surface RT 설치 → 비보호 T-001 → 공식 PlayReady SDK 어댑터/보호 T-002 순서. Netflix 서비스 구현은 M4 이전 금지.

## 환경과 기존 검증

- `/workspace/NetflixRT`, 기존 main checkout. 소스/문서/워크플로는 GitHub에 저장했다. 로컬 PC 개발 환경이나 유료 VM은 필수가 아니다.
- 호스트 순수 C# 5 로직 **14 passed / 0 failed**. GitHub host run `47297519705` 성공. WinRT 코드는 host project에서 제외된다.
- host-only .NET 8.0.428: `/workspace/.tools/dotnet`. `PATH=/workspace/.tools/dotnet:$PATH bash scripts/test-host.sh`. named mutex sandbox 제한 시 승인된 실행 흐름으로 같은 명령만 재시도한다.
- PlayReady 2.11.2154.0 공식 VSIX: 체크섬, ARM framework, SDKManifest, WinMD 76개 타입, EULA 검사 완료. 어댑터·보호 재생·framework 재배포 권리는 미확정. 이번 일반 미디어 앱에는 SDK를 넣지 않았다.
- RT 설치/영상/음성/DRM/Netflix는 모두 NOT_RUN. 개발자 라이선스·사이드로딩 자격은 자동 생성되지 않는다.
- SDK binary, 미디어, 개인 서명키, 계정/세션 비밀은 커밋하지 않는다. 첫 파티 공개 라이선스는 미확정이다.
- 사용자 PC를 꺼도 저장소/Cloud 파일과 GitHub의 완료 기록은 별개다. 다음 세션의 자동 복원/작업 지속은 보장하지 않으며 이 체크포인트로 재개한다.
