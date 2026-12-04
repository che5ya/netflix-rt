# 로드맵 / 후속 작업

현재 판단: **PoC 준비 Go, 실제 Netflix 클라이언트 개발은 보류**. 확인된 외부 장애물을 기능 확장으로 우회하지 않는다.

| 단계 | 현재 | 다음 완료 기준 |
|---|---|---|
| M0 문서/저장소 | 로컬 준비 완료 | GitHub 반영·이슈 발행은 아직 수행 안 함 |
| M1 원본/SDK 조사 | 원본 분석 완료, SDK 부분 BLOCKED | 공식 설치본·ARM API·재배포 조건 실제 확인 |
| M2 ARM 앱 | 소스 초안 준비, BLOCKED | 실제 SDK 프로젝트·서명된 ARM APPX·RT 설치/시작 |
| M3a 일반 재생 | 절차 준비, BLOCKED | T-001 화면/음성/조작/안전한 오류 |
| M3b PlayReady | 절차 준비, BLOCKED | T-002 정상 보호 출력 + T-003 실패 처리 |
| M3c Adaptive/DASH | NOT_RUN | Smooth와 DASH 각각 보호 전달/탐색/버퍼링 입증 |
| M4 서비스 Go/No-Go | NOT_RUN | Netflix의 허용된 접근·정상 호환 라이선스·재생 가능성 |
| M5~M7 서비스/UI/트랙 | M4 통과 후 | 정상 서비스 코어, 경량 UI, 자막·음성 |
| M8 성능 | 미측정 | 실제 RT CPU/메모리/디코딩·안정성 |
| M9 v0.1.0 | 미예정 | 라이선스·배포 조건·검증된 지원 범위 명시 |

## 이슈 초안 (아직 GitHub에 게시하지 않음)

### ENV-01 — 현재 Windows PC의 레거시 도구 가능성

사전 점검 스크립트를 실행하고 OS/기본 도구 존재 여부를 제공한다. 공식 SDK 설치 권한과 지원 상태를 확인한다. 기존 PC에서 불가능하면 Windows x64 VM 경로를 결정한다. 완료: VS 2013/MSBuild12/8.1 targets 실물 확인.

### SDK-01 — PlayReady 8.1 / ARM / 재배포 확인

공식 설치 파일, 서명·checksum, SDKManifest, WinMD, ARM reference/runtime, EULA/REDIST를 확인한다. 완료: 검증된 API 표와 합법적 dependency 목록. 확보 불가이면 M1/M2 BLOCKED를 유지한다.

### POC-01 — 최소 ARM APPX

실제 Blank App 템플릿에 소스 초안을 통합한다. WinRT 컴파일 오류를 대상 API 범위에서 해결한다. 완료: 올바른 OS/ARM manifest·서명·의존성을 가진 패키지와 빌드 기록.

### POC-02 — 공식 clear / protected / negative 시험

T-001 후 확인된 SDK 어댑터를 최소 구현한다. 완료: 물리 기기의 화면·음성, 라이선스 결과, 오류 복구·리소스 해제 보고. 실패 시 원인과 중단 게이트를 남긴다.

### LEGAL-01 — 첫 공개 전 조건

프로젝트 라이선스(MIT 후보), upstream 파일별 권리, SDK 재배포 및 상표/서비스 조건을 확인한다. 저장소 가시성은 변경하지 않았다. Netflix 접근이 허용되지 않거나 정상 라이선스가 불가능하면 서비스 연동 No-Go이며 공식 PoC만 유지한다.
