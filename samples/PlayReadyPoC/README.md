# PlayReady PoC 준비 소스

**실행 가능한 APPX가 아니다.** SDK를 설치한 Windows PC에서 Windows 8.1 Blank App 템플릿을 확인한 후 통합한다. 앱용 `.sln`/`.csproj`는 아직 생성하지 않았다.

- `MainPage.xaml*`: 공식 Windows 8.1 XAML media playback sample로 역사적 API 사용을 확인한 일반 미디어 화면 초안. ARM 컴파일/실행 `NOT_RUN`.
- `Logic/`: C# 5 상태 전환과 허용된 필드만 출력하는 진단. .NET 8 호스트 테스트 대상이며 WinRT/DRM을 실행하지 않는다.
- 일반 재생: Microsoft 공식 샘플의 비보호 MP4를 파일 선택기로 연다. OS의 기본 transport controls로 재생/일시정지/탐색한다. 파일 이름·경로·오류 문자열은 기록하지 않는다. 사용자는 docs/TEST_PLAN.md의 공식 fixture만 선택한다.
- 보호 재생 버튼: `Blocked / MissingSdk`를 표시한다. PlayReady API, 가짜 라이선스 응답, 보호 데이터를 일반 스트림으로 전달하는 코드는 없다.
- 각 시도는 식별자를 가진다. 취소된 파일 선택/열기 완료와 이전 MediaElement 이벤트는 새 시도를 변경하지 못한다. 페이지 이탈/중지/실패/종료 시 스트림을 해제한다.

`Playing`은 OS 이벤트 관찰값일 뿐 화면·음성·정상 라이선스 또는 검증 등급의 자동 합격 판정이 아니다. 순수 상태 모델은 최초 로드 및 오류 처리 준비용이며 라이선스 갱신, adaptive buffering, seek 완료 측정은 실제 SDK 통합 때 확장한다.

Windows 통합 및 signing: [BUILD_GUIDE](../../docs/BUILD_GUIDE.md). 실기기 절차: [TEST_PLAN](../../docs/TEST_PLAN.md).
