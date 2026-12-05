# Surface RT 8.1 미디어 진단 앱

> **2026-12-05 전환:** 아래 Store/APPX 내용은 과거 기록이다. 현재 배포 대상은 ARM32 desktop EXE이며 [데스크톱 빌드](DESKTOP_BUILD.md)와 [실행 안내](DESKTOP_QUICKSTART.md)를 우선한다. Store PlayReady SDK의 desktop 사용 가능성은 입증되지 않았다.

이 패키지는 **Windows RT 8.1 / ARM32 비보호 MP4 테스트용**이다. Netflix 로그인·재생과 PlayReady 보호 재생은 구현하지 않았다. 실제 RT 설치·재생은 아직 확인하지 않았다.

## 파일

- `NetflixRT.MediaPoC_1.0.0.0_ARM.appx`: Windows 8.1 SDK로 빌드한 진단 앱.
- `NetflixRT.LocalTest.cer`: 이번 빌드의 자체 서명 개발용 **공개** 인증서. 개인키는 전달하지 않는다.
- `SHA256SUMS.txt`, `report.json`: 체크섬, 소스 commit, 컴파일·패키지·서명 검증 증거.
- `clear-fixture.json`: 별도로 받을 Microsoft 공식 샘플 MP4의 고정 URL·체크섬.

## 설치 조건과 확인

1. 대상은 Windows RT **8.1**이다. 기존의 적법한 개발자 라이선스 또는 사이드로딩 자격이 있어야 한다. APPX와 인증서만으로 이 자격이 생기지 않는다. 현재 Microsoft의 구형 개발자 라이선스 발급 가능 여부는 미검증이다.
2. 다운로드한 APPX와 CER의 SHA-256을 `SHA256SUMS.txt`와 비교한다. PowerShell 4에서는 `Get-FileHash -Algorithm SHA256 <파일>`을 사용할 수 있다.
3. 인증서의 게시자가 `CN=NetflixRT.LocalTest`이고 지문이 `report.json`과 일치하는지 확인한다. 이 자체 서명 인증서를 신뢰할지 결정한 후, 기기의 허용된 개발용 배포 절차로 공개 CER를 **로컬 컴퓨터 / 신뢰할 수 있는 사람(Trusted People)** 저장소에 설치한다. 루트 인증 기관 저장소에 넣을 필요는 없다. 이 단계는 기기 신뢰 설정을 바꾸며 자동 실행하지 않는다.
4. 기존 사이드로딩 자격이 충족된 RT에서 PowerShell로 `Add-AppxPackage -Path .\NetflixRT.MediaPoC_1.0.0.0_ARM.appx`를 실행한다. 오류가 나면 오류 코드와 Windows 버전만 기록한다. 정책/라이선스 오류를 우회하지 않는다.
5. 시작 화면에서 **NetflixRT Media PoC**를 연다. `clear-fixture.json`의 MP4를 별도로 받아 RT에 옮기고 **공식 비보호 MP4 선택**을 누른다. 영상이 준비되면 화면 아래 기본 재생 컨트롤에서 재생한다.
6. 약 31초 영상의 화면·소리·일시정지·다시 재생·끝 도달을 확인한다. 앱 표시 상태, HRESULT(있을 때), 실제 화면/소리 여부를 보고한다. 이 작은 파일 성공은 480p/720p 성능이나 DRM 성공이 아니다.

`PlayReady 준비 상태` 버튼의 `Blocked/MissingSdk` 표시는 예상 결과다. 앱에는 별도 SDK 프레임워크 의존성이나 인터넷 권한이 없다. 빌드마다 테스트 인증서가 달라지므로 후속 빌드 설치 시 인증서 및 업데이트 조건을 다시 확인한다.

GitHub Actions 아티팩트는 7일 후 만료되므로 ZIP 전체를 보관한다. 기기 시험 기록은 저장소의 `docs/templates/DEVICE_REPORT.md`를 사용한다. 인증서 개인키·계정·쿠키·DRM 데이터는 기록하거나 공유하지 않는다.
