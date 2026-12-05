# Windows RT 8.1 ARM32 데스크톱 실행 확인

이 네이티브 데스크톱 EXE는 **Windows RT 8.1 / ARM32**에서 창 실행과 미디어 구성요소를 확인합니다. 2026-12-05 사용자 기기에서 창과 진단 버튼이 동작했습니다. 재생 검증은 후속 단계입니다. [실기기 기록](CHECKPOINT.md#surface-rt-실기기-확인-2026-12-05-kst)

1. `NetflixRT-DesktopProbe-ARM32.zip`을 풀고 폴더 전체를 RT에 복사합니다.
2. 필요하면 PowerShell의 `Get-FileHash -Algorithm SHA256 .\NetflixRT.DesktopProbe.exe` 결과를 `SHA256SUMS.txt`와 비교합니다.
3. `NetflixRT.DesktopProbe.exe`를 실행합니다. APPX 설치, .NET/UCRT 설치, 인증서 가져오기는 하지 않습니다. EXE는 미서명 개발용 파일이며, 실행 허용 여부는 기기의 기존 정책/설정에 따릅니다. 이 파일은 기기의 부팅·서명·보안 설정을 변경하지 않습니다.
4. **NetflixRT · ARM32 Desktop Probe** 창이 뜨면 **미디어 구성요소 확인**을 누릅니다. 결과 창에서 `Ctrl+C`로 문구를 복사할 수 있습니다. `mfplat.dll`, `mf.dll`, `evr.dll`, `mfplay.dll`의 로드/함수 존재 여부와 숫자 오류만 표시합니다.
5. 창이 뜨는지, 버튼 결과, 닫기 동작을 알려주세요. 시작부터 실패하면 오류 문구·코드와 Windows RT 버전만 기록합니다. 앱이 실행되지 않았다고 DRM 문제로 단정하지 않습니다.

구성요소는 System32에서만 조회합니다. 계정, 장치 식별자, 미디어, 네트워크 요청이나 DRM 라이선스를 읽지 않습니다. 구성요소 발견도 실제 재생 성공을 뜻하지 않습니다.

`build-report.json`은 실제 EXE의 ARMNT/PE32, GUI subsystem, OS/subsystem 6.3, AppContainer 없음, ARM unwind, CLR/CRT 의존성 없음, 허용된 시스템 DLL/API 목록을 검사한 결과입니다. 이 검사가 실기기 실행을 보장하지는 않습니다.

다음 단계는 **데스크톱 창 실행 확인 → Windows 8.1 데스크톱 미디어 API로 비보호 영상 → 별도로 검증된 정상 보호 경로**입니다. 이전 Store 앱용 PlayReady SDK가 이 EXE에서 동작한다고 가정하지 않습니다.
