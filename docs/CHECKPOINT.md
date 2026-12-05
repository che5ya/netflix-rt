# 데스크톱 전환 체크포인트

**2026-12-05 KST: 사용자가 ARM32 Windows desktop EXE를 필수로 지정해 작업을 재개했다. APPX 경로는 중단했다.** 12/04의 중단 요청과 Store 재실행 계획은 최신 지시로 대체된다. 당시 기록은 `docs/reports/2026-12-04-paused-checkpoint.md`에 보존한다.

## 현재 구현

- `samples/DesktopProbe/main.c`: freestanding C/Win32, ARM32 desktop 창과 시스템 미디어 DLL/export 관찰. 실제 재생·DRM·Netflix는 미구현.
- Linux Cloud에서 고정 LLVM/MinGW로 실제 EXE 생성 성공. 첫 검증된 파일 6,656 bytes, SHA-256 `f0213ebade1f6b10f10adfe6390613603fae983bd857465baeafbaabc7b33b16`.
- ARMNT/PE32/Thumb-2, GUI, OS/subsystem 6.3, AppContainer 없음, ARM unwind, ASLR/NX, manifest, 세 system DLL의 허용 API만 확인. .NET/CRT/APPX 의존성 없음. 미서명 native EXE.
- 잘못된 target 거부 테스트 6개 PASS. 이것은 바이너리 구조 검증이며 RT 실행은 NOT_RUN.
- `scripts/install-desktop-tools.py`, `build-desktop.py`, `inspect-desktop-pe.py`, `desktop-imports.json`, `desktop-toolchain.json`으로 재현한다.
- Compiler archive의 GitHub 제공 SHA-256 일치 확인. 현재 Cloud 도구는 `/workspace/.tools/llvm-mingw-20261202-ucrt-ubuntu-22.04-x86_64`.
- 빌드: `NETFLIXRT_LLVM_ROOT=/workspace/.tools/llvm-mingw-20261202-ucrt-ubuntu-22.04-x86_64 python3 scripts/build-desktop.py`.
- 결과 ZIP: `artifacts/desktop-probe/NetflixRT-DesktopProbe-ARM32.zip`. README/보고/체크섬/고지를 함께 전달한다.
- `desktop-probe.yml`은 수동 Linux CI. 기존 Windows Store 워크플로 3개는 `archive/store-ci/*.disabled`로 이동했으며 재실행하지 않는다.

## 완료한 Linux CI 검증

- run **47459224008** 성공: https://github.com/che5ya/NetflixRT/actions/runs/47459224008
- 소스 `6e5907782c2813cbad622c1bd39e8b0fa052bf4b`, clean checkout. 2026-12-05 10:07:25~10:07:45 KST, job 20초. 도구 fresh 다운로드/해시/추출 11초, 앱 build 및 검증·6개 테스트·업로드 모두 성공.
- Cloud local EXE와 CI EXE의 SHA-256 `f0213ebade1f6b10f10adfe6390613603fae983bd857465baeafbaabc7b33b16` 일치. 코드/리소스가 같은 빌드의 byte 재현성을 확인했다.
- GitHub artifact **15905722199**, `NetflixRT-DesktopProbe-ARM32-47459224008`, ZIP 9,945 bytes, 7일 보관. local ZIP은 다른 ZIP 메타데이터/보고 형식 때문에 9,795 bytes이며 내부 EXE checksum은 동일하다.
- `docs/research/desktop-build-ci.json`에 API/Check annotation 증거를 저장했다. `llvm-readobj`로도 ARMNT, 32bit, OS/subsystem 6.3, GUI, ARM exception table, CLR 없음, 세 system DLL을 별도로 읽었다.
- 실행 중인 Store 빌드는 시작하지 않았다. Windows/VS 설치 재시도는 필요 없다.

## 다음 게이트

1. Linux cross-build/검사/업로드 게이트는 완료했다. 새 코드 변경이 없으면 같은 검사를 반복할 필요가 없다.
2. 사용자가 기존 Windows RT 8.1 기기에서 EXE 창·구성요소 결과·닫기를 확인한다. 장치 서명/부팅/정책을 수정하는 도구는 만들거나 실행하지 않는다.
3. 관찰된 desktop 미디어 구성요소를 바탕으로 공식 비보호 영상 재생을 구현한다.
4. Store용 PlayReady SDK를 desktop에서 그대로 쓸 수 있다고 가정하지 않는다. 정상 ARM desktop 보호 경로가 입증되지 않으면 DRM/Netflix는 BLOCKED다.

HOP 소스/패키지는 이 환경에 없다. 다른 앱의 실패 원인은 사용자 보고이며 직접 분석한 것으로 기록하지 않는다. Windows RT 8.1의 APPX 형식 지원과 개별 패키지 실패를 구분하되, 이 프로젝트는 최신 desktop 요구를 따른다.

저장소 가시성은 마지막 조회에서 private였다. 사용자가 직접 public으로 전환하겠다고 했지만 에이전트는 변경하지 않았다. 소스는 main, 로컬 기존 checkout을 보존한다. GitHub 로그/아티팩트 CDN은 Cloud 네트워크에서 차단됐던 이력이 있으며 직접 생성한 ZIP은 Cloud 파일 링크로 전달할 수 있다.
