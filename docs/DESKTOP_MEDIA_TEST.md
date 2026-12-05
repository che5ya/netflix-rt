# Surface RT 비보호 MP4 재생 시험

`NetflixRT.DesktopMedia.exe`는 Windows RT 8.1 ARM32에서 영상과 음성 출력을 확인하는 데스크톱 진단 프로그램입니다. 2026-12-05 사용자 기기에서 공식 MP4의 영상과 음성 출력에 성공했습니다. [실기기 기록](CHECKPOINT.md#다음-게이트)

1. ZIP을 풀고 `NetflixRT.DesktopMedia.exe`를 Surface RT에 복사합니다. 이 파일은 기존 창 진단 EXE와 같은 방식으로 실행하는 미서명 개발용 EXE입니다.
2. 약 31초짜리 공식 Windows 8.1 샘플 MP4를 받아 RT의 로컬 폴더나 USB에 저장합니다. [LadyWashington_MultiLang.mp4 받기](https://raw.githubusercontent.com/microsoftarchive/msdn-code-gallery-microsoft/21cb9b6bc0da3b234c5854ecac449cb3bd261f29/Official%20Windows%20Platform%20Sample/Windows%208.1%20Store%20app%20samples/99866-Windows%208.1%20Store%20app%20samples/HTML%20media%20playback%20sample/JavaScript/media/LadyWashington_MultiLang.mp4)
3. EXE를 실행하고 **MP4 열기…**에서 받은 파일을 선택합니다. 재생은 자동으로 시작됩니다. **움직이는 영상이 보이는지**, **소리가 들리는지** 각각 확인해 주세요. `PLAYING`은 재생 시작 이벤트를 뜻하며 실제 출력은 눈과 귀로 확인합니다.
4. **일시정지 → 재생**, **중지 → 재생**을 눌러 보세요. 영상 끝까지 재생한 뒤 `ENDED`가 표시되는지와 창을 닫았을 때 소리가 멈추는지도 확인합니다.
5. 결과는 영상·소리 여부와 상태 문구만 전달해 주세요. 실패하면 하단 상태 칸을 선택해 오류 단계와 `0x…` 코드를 복사할 수 있습니다. 예를 들어 `MF_STARTUP`, `MFP_CREATE`, `OPEN_ITEM`, `SET_ITEM`, `PLAY`는 각각 다른 실패 지점을 표시합니다.

샘플은 H.264 160×96 영상과 AAC 음성 트랙을 담고 있습니다. SHA-256은 `8ae5ba579fd2c33d8819903c96e72c72d21a58ca128c49a20d493d43211a5e5c`입니다. ZIP의 `SHA256SUMS.txt`에는 EXE 등 ZIP 내부 파일의 체크섬이 있습니다.
