# 공개 참조 소스 조사

2026-12-04 KST, HTTPS Git 읽기로 아래 스냅샷을 확보했다. 실행하거나 서비스에 접속하지 않았다. 버전 문자열은 `addon.xml` 값이지 재생 성공/최신 릴리스의 보증이 아니다.

| 저장소 | 브랜치 | commit SHA | addon.xml |
|---|---|---|---|
| [CastagnaIT](https://github.com/CastagnaIT/plugin.video.netflix) | master | `7accc24cfbf2bf798c037996119e08e6334d64cb` | 1.23.5+matrix.1 |
| [lekma](https://github.com/lekma/plugin.video.netflix) | master | `3c5767d364c4f7f2e00850e2f4411f7aafa432c9` | 2.0.6 |
| [atrHusK](https://github.com/atrHusK/plugin.video.netflix) | master | `bf91b55089b06bd892eb6cd1457b3a87341fb5bf` | 2.0.7+atrHusK |
| [SchapplM](https://github.com/SchapplM/plugin.video.netflix) | htpc-fixes | `57b3d7abf8e4e7e9359408a8412f99ac5b10a81f` | 1.23.5+matrix.1 |

핸드오프의 atrHusK dev5 및 lekma 2.0.x 설명은 위 실제 관찰값으로 구체화했다. README의 개발 중단/일부 Linux·Android SD 제한 경고는 4개 스냅샷에 남아 있다. 사용자 성공 댓글은 재현하지 않았다.

## 파일별 조사

아래 경로는 `resources/lib/` 기준. **14개 파일 × 4개 저장소 모두 해당 파일에 `SPDX-License-Identifier: MIT`를 확인**했다. 파일별 전체 SHA-256, imports, manifest 의존성, 라이선스 문서 경로는 [upstream-lock.json](research/upstream-lock.json)에 있다. 이 결과는 저장소 전체에 대한 법적/재사용 허가 판정이 아니다.

| 파일 | 결합/역할 | 판단 |
|---|---|---|
| services/nfsession/session/access.py | 웹 접근, Kodi UI, DB | 책임 분리 참고; 서비스 접근 구현은 M4 이후 |
| services/nfsession/session/cookie.py | 쿠키, 세션 기반 클래스 | 민감정보 수명 설계 참고; 복사 안 함 |
| services/nfsession/session/http_requests.py | requests, 웹 상태, DB | OS HTTP로 새 구현 필요 |
| services/nfsession/session/path_requests.py | 경로 조회, 전역 G | 데이터 모델 참고 |
| services/nfsession/msl/msl_requests.py | JSON/압축/requests | 통신 구조 조사만 |
| services/nfsession/msl/msl_request_builder.py | 요청 생성, 전역 G | 단순 포팅 대상 아님 |
| services/nfsession/msl/default_crypto.py | Cryptodome, base_crypto | MSL 암호화; 영상 DRM 아님 |
| services/nfsession/msl/profiles.py | 프로파일, 전역 G | `playready` 이름은 DRM 지원 증거 아님 |
| services/nfsession/msl/msl_handler.py | DB/캐시/전역 G, Widevine 요청 | Windows PlayReady로 설정만 바꿀 수 없음 |
| services/nfsession/msl/converter.py | XML DASH, Widevine/ISA 확장 | 보호 포맷 구조 조사만 |
| services/nfsession/msl/events_handler.py | queue/thread/Kodi | 후속 시청 이벤트 참고 |
| services/http_server.py | HTTP server, IPC, pickle | 배포 앱에는 이전 안 함 |
| navigation/player.py | xbmcgui/xbmcplugin, InputStream Helper | WinRT 미디어로 새 구현 필요 |
| globals.py | Kodi/DB/전역 상태 | 전역 구조를 재사용하지 않음 |

4개 모두 `LICENSE.md`, `LICENSES/MIT.md`, `LICENSES/GPL-3.0-only.md`가 있다. GPL 문서의 존재를 무시하거나 모든 파일이 MIT라고 일반화하지 않는다. 실제 코드를 가져올 때 해당 파일 및 종속 파일의 저작권·SPDX·제3자 notice를 재검토한다. 이번 구현에는 upstream 코드를 복사하지 않았다.

## 포크 차이의 의미

원본 대비 `resources/lib/**/*.py`에서 추가되거나 내용이 다른 파일은 lekma 35개, atrHusK 37개, SchapplM 4개였다(삭제 파일을 포함하는 git diff 통계가 아님). lekma/atrHusK 변경은 탐색·웹 접근·IPC·DB·이벤트·프로파일 등에 걸쳐 있다. SchapplM은 device_utils, am_video_events, access, profiles에 한정된다.

조사한 스냅샷에서 `msl_handler.py`, `converter.py`, `navigation/player.py`는 네 저장소 모두 동일한 SHA-256이다. `drmType: widevine`, `com.widevine.alpha`, InputStream Adaptive 전용 보호 태그를 사용한다. 이 포크들이 Windows RT용 PlayReady 경로를 제공한다는 근거는 없다. 장치 식별/인증 정책 변경은 이전 후보에서 제외한다.

`addon.xml`의 공통 의존성은 Kodi Python 3.0.0, addon.signals 0.0.6+matrix.1, inputstreamhelper 0.5.0+matrix.1, pycryptodome 3.4.3, requests(버전 미지정), myconnpy 8.0.18+matrix.1이다. 앱 런타임으로 설치하지 않았다.

## 재현

참조 저장소는 대상 앱 checkout 밖의 작업 디렉터리에 clone하고 위 SHA로 checkout한다. 이후:

```sh
python3 scripts/audit-upstream.py /path/to/reference-checkouts > /tmp/upstream-lock.json
diff -u docs/research/upstream-lock.json /tmp/upstream-lock.json
```

부모 폴더 아래 `CastagnaIT`, `lekma`, `atrHusK`, `SchapplM` 이름을 사용한다. 스크립트는 commit과 깨끗한 작업 트리를 검증하고 소스를 실행하지 않는다. 참고 링크는 `https://github.com/OWNER/plugin.video.netflix/blob/SHA/PATH`로 고정해 읽을 수 있다.
