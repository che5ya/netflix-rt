# NetflixRT

공개 저장소: [che5ya/netflix-rt](https://github.com/che5ya/netflix-rt).

Windows RT 8.1 / ARM32의 Surface RT에서 네이티브 미디어 앱의 가능성을 검증한다. Netflix 공식 제품이나 제휴 앱이 아니다.

**2026-12-05 사용자 결정: 배포 대상은 ARM32 Windows 데스크톱 EXE다. APPX/AppContainer 경로는 중단했다.** 이전 C#/XAML Store 앱 자료는 역사적 참고이며 현재 구현 지침이 아니다.

## 현재 결과

| 항목 | 상태 |
|---|---|
| 네이티브 데스크톱 probe | Cloud와 GitHub Linux CI에서 ARM32 EXE 생성·검사 성공, 6,656 bytes, SHA-256 일치 |
| 바이너리 형식 | ARMNT/PE32/Thumb-2, Windows GUI, OS/subsystem 6.3, AppContainer 없음 |
| 실행 의존성 | kernel32/user32/gdi32의 허용 API만 사용. CRT/.NET/Store runtime 없음 |
| 잘못된 대상 거부 검사 | ARM64·AppContainer·Win10 subsystem·CLR·UCRT 등 6개 검사 통과 |
| RT 데스크톱 창 실행 | PASS — 사용자 기기에서 창과 진단 버튼 동작 확인, 미디어 DLL 4개의 로드·함수 조회 성공 |
| 비보호 영상 | PASS — 사용자 Surface RT에서 공식 H.264/AAC MP4의 영상과 음성 출력 확인 |
| Windows 보호 미디어 세션 | PASS — 사용자 Surface RT에서 보호 세션 생성·종료 성공 |
| PlayReady 소스 호환성 | PASS — 사용자 Surface RT에서 H.264/AAC 지원 조회와 보호 파일 인식 확인 |
| PlayReady 라이선스 및 보호 재생 | BLOCKED. 사용자 Surface RT에서 기본 설정과 엔진 생성 시 PMP를 지정한 설정 모두 초기화 조각 처리 중 `0xC00D715B`로 중단. 키 요청 콜백 미수신 |
| Netflix 재생 | 보류. 공식 PlayReady 시험 콘텐츠의 라이선스 수락과 보호 재생 확인이 선행되어야 함 |
| 기존 APPX 경로 | 보관됨. 패키지 생성 로그는 있었으나 후처리 지연으로 취소했으며 현재 목표에서 제외 |

비보호 재생 시험에 사용한 빌드와 절차를 다시 확인할 수 있다. [ARM32 재생 진단 ZIP](https://github.com/che5ya/netflix-rt/actions/runs/47497635819/artifacts/15922403983) · [Surface RT 재생 시험 안내](docs/DESKTOP_MEDIA_TEST.md)

첫 데스크톱 창 진단 빌드의 기록은 별도로 확인할 수 있다. [창 진단 CI](https://github.com/che5ya/netflix-rt/actions/runs/47459224008)

## 빌드 및 기기 확인

현재 Linux Cloud에서 직접 빌드한다. 별도 Windows VM이나 VS 2013 전체 설치가 이 probe에는 필요하지 않다.

```sh
python3 scripts/install-desktop-tools.py
python3 scripts/build-desktop.py --media
python3 tests/DesktopBinary/check_rejections.py --media
```

`artifacts/desktop-media/NetflixRT-DesktopMedia-ARM32.zip`에는 미서명 개발용 EXE, 실행 안내, PE 검사 보고, 체크섬, 제3자 고지가 들어 있다. `--media`를 빼면 이전 창 진단을 재현할 수 있다. [빌드 안내](docs/DESKTOP_BUILD.md)

GitHub에서 **Build Windows RT 8.1 ARM32 desktop probe**를 수동 실행하면 창 진단과 재생 진단을 빌드하고 각각 아티팩트로 올린다. 재생 진단 아티팩트 보관 기간은 14일이다.

`--pmp`는 보호 미디어 세션 생성·종료를 확인하는 `NetflixRT.DesktopPmp.exe`를 빌드한다. 이 진단도 같은 GitHub 작업에서 14일 보관한다. [보호 미디어 세션 진단 ZIP](https://github.com/che5ya/netflix-rt/actions/runs/47519602892/artifacts/15931709777) · [시험 안내](docs/DESKTOP_PMP_TEST.md)

`--playready`는 Windows 8.1의 PlayReady 지원 조회와 공식 보호 파일 인식을 시험하는 `NetflixRT.DesktopPlayReady.exe`를 빌드한다. [PlayReady 호환성 진단 ZIP](https://github.com/che5ya/netflix-rt/actions/runs/47526895138/artifacts/15936035417) · [시험 안내](docs/DESKTOP_PLAYREADY_TEST.md)

`--license`는 Microsoft 공식 CENC 조각을 Windows 스트리밍 버퍼에 넣고 PlayReady 키 요청을 확인하는 `NetflixRT.DesktopLicense.exe`를 빌드한다. 최신 진단은 Media Engine 생성 시 보호 경로를 지정한다. [CENC PMP 진단 ZIP](https://github.com/che5ya/netflix-rt/actions/runs/47552823257/artifacts/15946656888) · [시험 안내](docs/DESKTOP_LICENSE_TEST.md)

`--pmp-topology`는 Windows 보호 프로세스 안에서 비보호 영상과 공식 보호 AAC의 출력 경로를 검사하는 `NetflixRT.DesktopPmpTopology.exe`를 빌드한다. [PMP Remote Outputs 진단 ZIP](https://github.com/che5ya/netflix-rt/actions/runs/47549933372/artifacts/15945555922) · [시험 안내](docs/DESKTOP_PMP_TOPOLOGY_TEST.md)

## 자료

- [데스크톱 전환·도구·검증 범위](docs/DESKTOP_BUILD.md)
- [실기기 실행 안내](docs/DESKTOP_QUICKSTART.md)
- [호환성 등급](docs/COMPATIBILITY.md)
- [아키텍처](docs/ARCHITECTURE.md)
- [작업 재개 체크포인트](docs/CHECKPOINT.md)
- [PlayReady 조사](docs/PLAYREADY_RESEARCH.md) — Store SDK 연구이며 desktop 지원 증거가 아님
- [원본 핸드오프](docs/HANDOFF.md) — 사용자 원본 그대로 보존; 최신 desktop 지시가 우선

순수 C# 상태 모델의 기존 호스트 테스트 14개는 이전 설계의 검증 기록이며 새 native EXE 실행을 검증하지 않는다. 프로젝트 전체 공개 라이선스는 아직 선택하지 않았다. [NOTICE](NOTICE)를 참고한다.
