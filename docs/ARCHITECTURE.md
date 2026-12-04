# PoC 아키텍처

```mermaid
flowchart LR
    UI[Windows 8.1 XAML 진단 화면] --> SESSION[C# 5 상태와 안전 진단]
    UI --> CLEAR[MediaElement + 공식 비보호 파일]
    FUTURE[SDK 확인 후 보호 재생 어댑터] --> PR[Windows 8.1 PlayReady SDK]
    PR --> PMP[OS 보호 미디어 경로]
```

현재 `samples/PlayReadyPoC/Logic`은 호스트에서 컴파일/실행했다. Windows 8.1 빌드 도구 설치와 공식 legacy 프로젝트 구조를 검사한 뒤 `samples/PlayReadyPoC/NetflixRT.Poc.Sample.csproj`를 작성했다. ARM 컴파일·패키지·서명은 Windows CI로 검증하며 실기기 결과와 구분한다. 보호 재생 어댑터는 아직 없다.

## 책임

- `PlaybackSession`: 한 번의 초기 재생 시도에 대한 상태 전환. 생성 번호로 늦은 콜백을 거부하고, 종료 상태에서 재생으로 돌아가지 않는다. 보호 시도는 라이선스 관찰 전에 `Ready`에 도달할 수 없다. 이 모델은 DRM 검증기가 아니다.
- `SafeDiagnostic`: stage/failure/numeric HRESULT만 출력한다. URL, Exception 문자열, HTTP body 또는 라이선스 객체를 인자로 받지 않는다. 문자열을 사후 마스킹하는 대신 민감한 입력을 받지 않는 방식이다.
- `MainPage`: 비보호 MP4 선택과 `MediaElement` 소유권. 열린 스트림을 유지하고 중지/실패/종료/페이지 이탈/일시중단 때 해제한다. 이전 요소의 이벤트를 차단한다. Netflix 탐색 UI가 아니다.
- 향후 PlayReady 어댑터: 확인된 SDK 서비스 요청/완료 규약, 취소·시간제한, 초기화 및 라이선스 오류 분류. API명·GUID·서비스 요청 루프를 추측하여 작성하지 않는다.

초기화 → Opening → (보호 콘텐츠면 AcquiringLicense) → Ready → Playing ↔ Paused → Completed. 실패/취소/SDK 부재는 각각 Failed/Cancelled/Blocked다. 실제 미디어 이벤트의 순서·재진입·버퍼링·라이선스 갱신은 SDK 및 실기기 통합 때 확인한다.

PlayReady 초기화와 MSL 통신 암호화는 다른 책임이다. 현재 MSL·인증·카탈로그·저장소 계층을 만들지 않는다. OS 미디어 파이프라인 밖으로 복호화 데이터를 내보내지 않는다.

## 검증 경계

호스트 테스트는 동일한 C# 순수 소스를 `LangVersion=5`로 컴파일한다. .NET 8의 참조 어셈블리는 Windows 8.1의 API 표면과 같지 않으므로 언어/로직 테스트에 한정한다. WinRT 소스는 이 빌드에 포함하지 않는다. C# 5 문법 통과도 Store App API 가용성이나 ARM ABI 검증을 대신하지 않는다.
