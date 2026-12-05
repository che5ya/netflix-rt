# 공식 테스트 콘텐츠 PoC 시험

> **2026-12-05 전환:** 아래 Store/APPX 내용은 과거 기록이다. 현재 배포 대상은 ARM32 desktop EXE이며 [데스크톱 빌드](DESKTOP_BUILD.md)와 [실행 안내](DESKTOP_QUICKSTART.md)를 우선한다. Store PlayReady SDK의 desktop 사용 가능성은 입증되지 않았다.

실행 순서: Windows 도구 확인 → ARM 빌드/정상 서명 → RT 설치/실행 → 비보호 T-001 → 보호 T-002 → 실패 처리 T-003 → adaptive/DASH 별도 시험. 소스 파일이나 호스트 테스트만으로 다음 게이트를 통과시키지 않는다.

## 선행 기록

[DEVICE_REPORT](templates/DEVICE_REPORT.md)를 복사한다. OS/펌웨어·SDK 버전·아키텍처·장치 모델·탈옥 상태(관찰/사용자 보고 구분), 서명된 APPX SHA-256, source revision을 기록한다. 장치 식별자, 계정, 키, 쿠키, 전체 로컬 경로는 수집하지 않는다. 화면·음성 결과는 직접 관찰한다.

미디어는 [PLAYREADY_RESEARCH](PLAYREADY_RESEARCH.md)의 Microsoft 공식 원본에서만 확보하고 original URL/조회일/파일 SHA-256/실제 codec·container·길이·크기·암호화·보안 수준을 적는다. 테스트 영상/SDK를 저장소에 넣지 않는다. `.mp4` 확장자나 HTTP 200만으로 콘텐츠/재생을 검증하지 않는다.

## T-001 — 일반 미디어

1. 공식 Windows 8.1 archive의 비보호 `LadyWashington_MultiLang.mp4`를 검증하여 기기에 준비한다. 위치는 연구 문서를 따른다. 다운로드 시 공식 SHA 고정 경로를 사용한다. 이 파일의 실제 codec 조사 결과는 현재 보고서에 기록한다.
2. PoC에서 해당 파일을 선택한다. `Opening → Ready`, 기본 controls를 통한 `Playing`을 관찰한다.
3. 실제 화면과 음성 출력을 각각 확인한다. 전체 화면, 일시정지·재개, 1회 탐색, 종료/중지를 수행한다.
4. 파일 선택 취소, 연속 선택, 중지 직후 다시 열기, 페이지 이탈, 앱 일시중단을 시험한다. 이전 파일의 지연 이벤트가 새 상태를 변경하지 않아야 한다.
5. 정상 출력, 재생/중지 가능, 치명적 오류 없음이면 해당 실기기 미디어 시험 PASS. 프레임·메모리·재생 시간은 실제 측정값만 기록한다.

로컬 파일은 네트워크/DRM과 렌더링·코덱 문제를 분리한다. 원격 H.264/AAC 시험은 공식 유효 URL과 TLS/HTTP 경로를 따로 확인한 후 추가한다. 현재 스켈레톤에는 원격 URL 입력을 제공하지 않는다.

## T-002 — PlayReady 정상 보호 재생

**현재 BLOCKED: SDK 어댑터 미구현.** `PlayReady 준비 상태` 버튼의 Blocked는 시험 성공이 아니다.

1. 실제 SDK의 ARM 지원, 합법적 SDK/앱 배포 조건 및 공식 서비스 요청 처리를 먼저 확인한다.
2. Microsoft PlayReady 2.x 공식 protected Smooth Streaming 후보를 선택하고 필요하면 검증된 Smooth SDK를 구성한다. 같은 clear 버전과 비교한다. DASH 재생을 대신 입증했다고 기록하지 않는다.
3. 문서화된 정상 테스트 라이선스 서버를 사용한다. 오래된 embedded LA_URL을 무조건 신뢰하지 않는다. 서비스의 실제 정책·클라이언트 지원을 기록하고 인증서/검증을 비활성화하지 않는다.
4. 초기화 → 정상 라이선스 완료 → 보호 미디어 출력의 각 단계를 구별한다. 요청/응답 본문·license 객체·키는 출력/저장하지 않는다.
5. 실제 화면과 음성 출력이 모두 있어야 최소 합격이다. 가능한 경우 5분, 짧은 콘텐츠면 전체 길이와 실제 연속 재생 시간을 기록한다. 일시정지·재개·탐색 1회를 확인하고 반복 재생 여부를 별도 적는다.
6. clear 재생 성공만으로 DRM 성공을 선언하지 않는다. 정상 라이선스 후 출력이 없으면 DRM/렌더링 원인을 조사한다. 순정 기기 비교는 가능할 때 별도 수행하며 현재 기기를 초기화하지 않는다.

## T-003 — 오류와 복구

허가된 테스트 콘텐츠의 연결 실패/취소 또는 테스트 서버가 공식 제공하는 거부 조건을 사용한다. 실제 콘텐츠 정책을 완화하거나 Netflix 요청을 변경하는 시험은 하지 않는다.

- 네트워크 접근 실패 / TLS 오류 / 초기화 실패 / 정상 라이선스 거부 / 포맷·디코딩 오류를 가능한 증거 수준에서 구분한다. 일반 `MediaFailed`만 있으면 `Media`로 남기며 세부 원인을 추측하지 않는다.
- 실패 후 보호 콘텐츠가 출력되지 않아야 한다. 앱이 응답하며 중지/새 시도 또는 안전 종료가 가능해야 한다.
- 로그는 stage/category/HRESULT만 포함한다. Exception.Message, URL, file path, HTTP/DRM body, cookies, tokens가 없어야 한다.
- 예상된 라이선스 거부를 올바르게 처리하면 **T-003 PASS**로 기록할 수 있다. 그러나 이 시험으로 `RT_DRM_VERIFIED`나 정상 보호 재생을 PASS로 바꾸지 않는다.

## 호스트/CI

`bash scripts/test-host.sh`는 순수 상태 전환 및 허용된 진단 출력만 검증한다. 14개 테스트가 실제 실행되고 nonzero exit가 CI로 전달된다. 라이선스 이벤트는 로직 입력일 뿐 실제 DRM이 아니다. `.github/workflows/host.yml`은 Linux 검사다. `arm-build.yml`은 수동 실행하는 GitHub Windows 작업이며, 검증된 Microsoft 설치본으로 VS 2013/Windows 8.1 도구를 구성하고 ARM 컴파일·APPX manifest/PE/의존성·테스트 서명을 검사한다. SDK 바이너리나 개인키를 아티팩트에 넣지 않는다. self-hosted runner는 없다.

## 오류 분류

| 단계 | 허용 진단 | 후속 확인 |
|---|---|---|
| 설치/SDK | MissingSdk / BLOCKED | 제품·버전·ARM·EULA·패키지 의존 |
| 네트워크 | Network / Tls | 실제 호스트·HTTP 상태·신뢰 경로, 민감 URL 미기록 |
| 보호 초기화 | DrmInitialization | SDK HRESULT·장치 보호 경로 |
| 라이선스 | LicenseDenied | 정상 테스트 조건·서비스 응답 상태만 |
| 미디어 | Media / UnsupportedFormat | container/codec·장치 디코딩·출력 |
| 취소 | Cancelled | 늦은 이벤트 무시·리소스 해제 |

소스 초안은 local-file 일반 미디어 오류와 SDK 부재만 연결되어 있다. 나머지 분류는 실제 API 어댑터 구현 후 증거가 있을 때 사용한다.
