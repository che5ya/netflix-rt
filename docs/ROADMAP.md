# 로드맵 / 후속 작업

현재 판단: **PoC 준비 Go, 실제 Netflix 클라이언트 개발은 보류**. 확인된 외부 장애물을 기능 확장으로 우회하지 않는다.

| 단계 | 현재 | 다음 완료 기준 |
|---|---|---|
| M0 문서/저장소 | 비공개 GitHub main에 코드·문서 반영 완료 | 이슈는 문서 초안으로 유지 |
| M1 원본/SDK 조사 | 원본 분석, PlayReady 2.11 패키지·ARM 파일·WinMD·EULA 검사, VS 2013 설치 검증 완료 | SDK 통합과 framework 재배포 조건 확정 |
| M2 ARM 앱 | ARM EXE/APPX 생성 로그 확인. 후처리 지연으로 취소, 사용자 요청으로 일시 중단 | 검사된 ARM APPX·RT 설치/시작 |
| M3a 일반 재생 | 절차 준비, BLOCKED | T-001 화면/음성/조작/안전한 오류 |
| M3b PlayReady | 절차 준비, BLOCKED | T-002 정상 보호 출력 + T-003 실패 처리 |
| M3c Adaptive/DASH | NOT_RUN | Smooth와 DASH 각각 보호 전달/탐색/버퍼링 입증 |
| M4 서비스 Go/No-Go | NOT_RUN | Netflix의 허용된 접근·정상 호환 라이선스·재생 가능성 |
| M5~M7 서비스/UI/트랙 | M4 통과 후 | 정상 서비스 코어, 경량 UI, 자막·음성 |
| M8 성능 | 미측정 | 실제 RT CPU/메모리/디코딩·안정성 |
| M9 v0.1.0 | 미예정 | 라이선스·배포 조건·검증된 지원 범위 명시 |

## 이슈 초안 (아직 GitHub에 게시하지 않음)

### ENV-01 — Windows 클라우드의 레거시 도구 (완료)

GitHub의 기본 `windows-2022` 실행기에서 Microsoft 공식 ISO 체크섬·설치 파일 서명을 확인하고 VS 2013 Community Update 5를 설치했다. 설치 exit 0, 재부팅 없음, MSBuild12/8.1 targets/WinMD/MakeAppx/SignTool 존재 확인. [증거](research/windows-toolchain-inspection.json). 별도 유료 VM이나 로컬 개발 환경을 필수로 요구하지 않는다.

### SDK-01 — PlayReady 8.1 / ARM / 재배포 확인

공식 설치 파일, 서명·checksum, SDKManifest, WinMD, ARM reference/runtime, EULA/REDIST를 확인한다. 완료: 검증된 API 표와 합법적 dependency 목록. 확보 불가이면 M1/M2 BLOCKED를 유지한다.

### POC-01 — 최소 ARM APPX

설치된 레거시 도구와 [공식 Windows 8.1 프로젝트 구조](research/legacy-project-reference.md)를 기준으로 최소 ARM 앱을 작성했다. WinRT 컴파일 오류를 대상 API 범위에서 해결한다. 완료: 올바른 OS/ARM manifest·PE·서명·의존성을 가진 패키지와 빌드 기록.

### POC-02 — 공식 clear / protected / negative 시험

T-001 후 확인된 SDK 어댑터를 최소 구현한다. 완료: 물리 기기의 화면·음성, 라이선스 결과, 오류 복구·리소스 해제 보고. 실패 시 원인과 중단 게이트를 남긴다.

### LEGAL-01 — 첫 공개 전 조건

프로젝트 라이선스(MIT 후보), upstream 파일별 권리, SDK 재배포 및 상표/서비스 조건을 확인한다. 저장소 가시성은 변경하지 않았다. Netflix 접근이 허용되지 않거나 정상 라이선스가 불가능하면 서비스 연동 No-Go이며 공식 PoC만 유지한다.
