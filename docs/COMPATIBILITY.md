# 호환성 / 검증 등급

2026-12-05. 현재 대상은 **Windows RT 8.1 ARM32 desktop EXE**다. 아래 구조 검증과 실제 실행을 구분한다.

| 검증 | 결과 | 근거/제한 |
|---|---|---|
| DESKTOP_BINARY_STRUCTURE_VERIFIED | PASS (Cloud 및 GitHub Linux CI) | ARMNT/PE32/Thumb-2, GUI, OS/subsystem 6.3, AppContainer 없음, ARM unwind, manifest, 허용 import |
| 잘못된 대상 거부 검사 | PASS | 정상 EXE + ARM64/AppContainer/Win10/CLR/UCRT 변형, 6 tests |
| RT_DESKTOP_LAUNCH_VERIFIED | PASS (사용자 기기) | 사용자 사진에서 창·진단 버튼 동작 및 미디어 DLL 4개의 로드·함수 주소 조회 확인. 종료 동작은 미확인. [실기기 기록](CHECKPOINT.md#surface-rt-실기기-확인-2026-12-05-kst) |
| RT_MEDIA_VERIFIED | PASS (사용자 기기) | 공식 H.264/AAC MP4의 영상·음성 출력. 일시정지·재개·종료 동작은 미확인. [실기기 기록](CHECKPOINT.md#다음-게이트) |
| Windows 보호 세션 생성·종료 | PASS (사용자 기기) | `PMP_CREATE`와 `PMP_SHUTDOWN` 모두 `S_OK`. [실기기 기록](CHECKPOINT.md#다음-게이트) |
| Windows 8.1 PlayReady 소스 호환성 | PASS (사용자 기기) | Microsoft 공식 샘플에서 `PLAYREADY_TYPE: YES`, `SOURCE_PROTECTION: REQUIRED`. [실기기 기록](CHECKPOINT.md#다음-게이트) |
| 비보호 영상의 일반/PMP 세션 시작 | PASS (사용자 기기 로그) | Lady Washington의 일반 및 보호 세션에서 토폴로지 준비와 시작 이벤트 확인 |
| 보호 프로세스 내부 소스 해석 | PASS (사용자 기기 로그) | PMP 리졸버에서 Tears of Steel 영상·AAC와 Lady Washington MP4 소스 해석을 확인했다. |
| 보호 프로세스 내부 소스의 토폴로지 | FAIL (사용자 기기 로그) | PMP에서 생성한 비보호 영상과 보호 AAC 소스 모두 토폴로지 설정에서 `0x8000FFFF`를 반환했다. |
| CENC 스트리밍 보호 경로 검증 | FAIL (사용자 기기 로그) | 기본 설정 `0x01`과 PMP 추가 설정 `0x03` 모두 스트리밍 버퍼가 열린 뒤 초기화 조각 처리 중 `0xC00D715B` 발생. |
| 공식 테스트 라이선스 수락 | BLOCKED | 원본 초기화 데이터 단독 시험에서 요청 콜백 대기 시간 초과. 두 스트리밍 설정에서는 보호 경로 검증이 키 요청보다 먼저 실패했다. [시험 안내](DESKTOP_LICENSE_TEST.md) |
| RT_DRM_VERIFIED | BLOCKED | 시험한 데스크톱 경로에서 공식 라이선스 수락과 보호 영상·음성 출력 확인에 도달하지 못했다. |
| NETFLIX_PLAYBACK_VERIFIED | BLOCKED | M4 미통과, 서비스 구현 없음 |

과거 Store 앱의 ARM 출력/APPX 생성 로그, C# 호스트 테스트 14개, SDK metadata 검사는 별도 기록이다. 현재 desktop 실행 검증으로 승계하지 않는다. Windows 10 ARM32/ARM64, x86/x64, APPX 내 EXE는 이 대상의 대체물이 아니다.

검사 정책은 `scripts/desktop-imports.json`, 실행 안내는 `DESKTOP_QUICKSTART.md`, 빌드 도구와 검사 범위는 `DESKTOP_BUILD.md`에 있다. 실기기 결과는 위에 기록한 사용자 기기와 확인한 동작에 한정한다.

실제 CI: https://github.com/che5ya/netflix-rt/actions/runs/47459224008 . 소스 `6e5907782c2813cbad622c1bd39e8b0fa052bf4b`, job 20초. 로컬/CI EXE SHA-256이 일치했다. [검증 기록](research/desktop-build-ci.json).
