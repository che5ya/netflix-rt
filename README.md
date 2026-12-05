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
| 비보호 영상 / DRM / Netflix | 비보호 재생 미검증, DRM 및 Netflix 연동 보류 |
| 기존 APPX 경로 | 보관됨. 패키지 생성 로그는 있었으나 후처리 지연으로 취소했으며 현재 목표에서 제외 |

[검증된 첫 데스크톱 probe 다운로드](https://github.com/che5ya/netflix-rt/actions/runs/47459224008/artifacts/15905722199) · [성공한 CI](https://github.com/che5ya/netflix-rt/actions/runs/47459224008) (job 20초, 아티팩트 7일 보관). 이 다운로드는 실행 진단용이며 미디어/Netflix 앱 완성본이 아니다.

## 빌드 및 기기 확인

현재 Linux Cloud에서 직접 빌드한다. 별도 Windows VM이나 VS 2013 전체 설치가 이 probe에는 필요하지 않다.

```sh
python3 scripts/install-desktop-tools.py
python3 scripts/build-desktop.py
python3 tests/DesktopBinary/check_rejections.py
```

결과 ZIP: `artifacts/desktop-probe/NetflixRT-DesktopProbe-ARM32.zip`. 미서명 개발용 EXE, 실행 안내, PE 검사 보고, 체크섬, 제3자 고지를 포함한다. 실제 기기의 실행 허용과 동작은 별도다. [실행 안내](docs/DESKTOP_QUICKSTART.md)대로 창과 **미디어 구성요소 확인** 버튼을 시험한다.

GitHub에서는 **Build Windows RT 8.1 ARM32 desktop probe**를 수동 실행한다. Ubuntu 실행기에서 같은 빌드/검사를 수행하고 아티팩트를 7일 보관한다. 기존 Store CI 정의는 `archive/store-ci`에 보존했다.

## 자료

- [데스크톱 전환·도구·검증 범위](docs/DESKTOP_BUILD.md)
- [실기기 실행 안내](docs/DESKTOP_QUICKSTART.md)
- [호환성 등급](docs/COMPATIBILITY.md)
- [아키텍처](docs/ARCHITECTURE.md)
- [작업 재개 체크포인트](docs/CHECKPOINT.md)
- [PlayReady 조사](docs/PLAYREADY_RESEARCH.md) — Store SDK 연구이며 desktop 지원 증거가 아님
- [원본 핸드오프](docs/HANDOFF.md) — 사용자 원본 그대로 보존; 최신 desktop 지시가 우선

순수 C# 상태 모델의 기존 호스트 테스트 14개는 이전 설계의 검증 기록이며 새 native EXE 실행을 검증하지 않는다. 프로젝트 전체 공개 라이선스는 아직 선택하지 않았다. [NOTICE](NOTICE)를 참고한다.
