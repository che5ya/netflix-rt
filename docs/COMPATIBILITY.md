# 호환성 / 검증 등급

2026-12-05. 현재 대상은 **Windows RT 8.1 ARM32 desktop EXE**다. 아래 구조 검증과 실제 실행을 구분한다.

| 검증 | 결과 | 근거/제한 |
|---|---|---|
| DESKTOP_BINARY_STRUCTURE_VERIFIED | PASS (Cloud 및 GitHub Linux CI) | ARMNT/PE32/Thumb-2, GUI, OS/subsystem 6.3, AppContainer 없음, ARM unwind, manifest, 허용 import |
| 잘못된 대상 거부 검사 | PASS | 정상 EXE + ARM64/AppContainer/Win10/CLR/UCRT 변형, 6 tests |
| RT_DESKTOP_LAUNCH_VERIFIED | NOT_RUN | 기존 기기에서 창·버튼·종료 시험 필요; 미서명 파일의 실행 허용은 기기 조건에 따름 |
| RT_MEDIA_VERIFIED | NOT_RUN | desktop 재생 구현 전, DLL/export 존재로 대체 불가 |
| RT_DRM_VERIFIED | BLOCKED | Store SDK는 desktop 지원 증거가 아님; 정상 ARM desktop 보호 경로 미검증 |
| NETFLIX_PLAYBACK_VERIFIED | BLOCKED | M4 미통과, 서비스 구현 없음 |

과거 Store 앱의 ARM 출력/APPX 생성 로그, C# 호스트 테스트 14개, SDK metadata 검사는 별도 기록이다. 현재 desktop 실행 검증으로 승계하지 않는다. Windows 10 ARM32/ARM64, x86/x64, APPX 내 EXE는 이 대상의 대체물이 아니다.

검사 정책은 `scripts/desktop-imports.json`, 실행 안내는 `DESKTOP_QUICKSTART.md`, 정확한 도구/범위는 `DESKTOP_BUILD.md`를 따른다. 이 표의 PASS는 물리 Surface RT에서 동작한다고 선언하는 것이 아니다.

실제 CI: https://github.com/che5ya/netflix-rt/actions/runs/47459224008 . 소스 `6e5907782c2813cbad622c1bd39e8b0fa052bf4b`, job 20초. 로컬/CI EXE SHA-256이 일치했다. [검증 기록](research/desktop-build-ci.json).
