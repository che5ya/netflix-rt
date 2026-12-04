# 작업 재개 체크포인트

2026-12-04 KST. 이번 턴의 M0/M1 및 M2/M3 **준비 작업은 완료**, 실제 SDK/ARM/실기기 단계는 차단 상태다. 상세 내용은 [검증 보고](reports/2026-12-04.md)를 먼저 읽는다.

- 사용자 PC 재시작 예정. Cloud 파일은 사용자 PC와 별도다. 세션 지속/새 환경 복원은 보장하지 않았고 이 체크포인트로 재개한다.
- 사용자 희망: 가능하면 현재 PC에서 빌드. 레거시 SDK는 미설치. 연결된 실행기는 Linux x64뿐이다. Windows PC/Surface RT 직접 제어 수단은 없다.
- `/workspace/NetflixRT`: 기존 isolated checkout, unborn `work`, GitHub 읽기 성공·원격 refs 없음. 신규 파일은 로컬 작업 트리에 있다. push/commit/공개/PR 미수행.
- C# 5 순수 로직 **14 tests passed / 0 failed**. WinRT 초안은 host project에서 제외했고 Windows compile은 NOT_RUN.
- `/workspace/.tools/dotnet`: host-only SDK 8.0.428, official SHA-512 확인. `export PATH=/workspace/.tools/dotnet:$PATH` 후 `bash scripts/test-host.sh`. sandbox named mutex 제한 시 실행 도구의 승인 흐름으로 동일 명령을 밖에서 실행한다.
- 호스트 도구 fresh 설치와 재실행도 검증했다. `/tmp/netflixrt-host-sdk-repro` 및 `/tmp/netflixrt-research`는 임시이며 재생성 가능하다. 연구 SHA/파일 inventory는 `docs/research`에 보존되어 있다.
- `MainPage.xaml*`는 source-only. 보호 버튼은 MissingSdk. 실제 8.1 SDK 확인 전 앱 프로젝트/API를 추측하지 않는다.
- `scripts/Test-LegacyPrerequisites.ps1`은 Windows에서만 읽기 전용 점검. 아직 Windows 실행 안 함. 다음 PC 작업으로 이 출력을 받아 실제 SDK 확보부터 진행한다.
- 환경 초안에 install_script/start_skill 및 Microsoft 공식 도메인 3개를 저장했다. runtime 적용·publish·새 task 복원은 미완료다. 추가 secrets는 없다.
- 첫 파티 라이선스는 미확정(MIT 후보), SDK EULA/ARM/redistribution 미검증. 앱/SDK/media/서명키는 배포하지 않았다.
- `artifacts/NetflixRT-m0-m1-source.zip`은 현재 소스/문서 전달용이며 APPX가 아니다. ZIP 무결성과 파일 목록을 확인하며 소스 checksum은 같은 위치의 `.sha256` 파일에 남긴다.

재개 시: AGENTS.md → README.md → 보고서 → `git status --short` → 실제 파일/도구 확인. 다음 선행 조건은 Windows x64의 VS 2013 + Windows 8.1 / PlayReady SDK이며, 실제 서명 ARM 빌드와 Surface RT 출력까지 성공 상태를 올리지 않는다. M4 이전 Netflix 서비스/UI 구현 금지.
