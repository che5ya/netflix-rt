# Surface RT PlayReady CENC 보호 경로 시험

`NetflixRT.DesktopLicense.exe`는 Microsoft 공식 **Tears of Steel**의 CENC 초기화 조각과 영상 조각 3개를 Windows RT 8.1 스트리밍 버퍼에 넣습니다. 기본 설정과 `MF_MEDIA_ENGINE_USE_PMP_FOR_ALL_CONTENT` 옵션을 추가한 설정을 같은 조각으로 비교했습니다. 사용자 Surface RT에서 두 설정 모두 버퍼를 열고 초기화 조각을 제출한 뒤 보호 재생 경로 검증 오류 `0xC00D715B`를 반환했습니다. 두 시험에서 키 요청 콜백은 관찰되지 않았습니다. [실기기 시험 기록](CHECKPOINT.md#다음-게이트) · [Microsoft 보호 미디어 경로 옵션](https://learn.microsoft.com/windows/win32/api/mfmediaengine/ne-mfmediaengine-mf_media_engine_protection_flags)

1. 인터넷에 연결된 RT에서 ZIP을 풀고 `NetflixRT.DesktopLicense.exe`를 실행한 뒤 첫 창에서 **예**를 누릅니다. 초기화 조각과 영상 조각의 합계는 약 30KB입니다. EXE가 원본의 SHA-256을 검증합니다. [공식 샘플 출처와 체크섬](https://github.com/che5ya/netflix-rt/blob/main/docs/research/cenc-fixture.json)
2. **CENC PMP** 결과 창을 `Ctrl+C`로 복사합니다. `MEDIA_ENGINE_PROTECTION_FLAGS 0x00000003`은 이 시험의 설정입니다. `MSE_FRAGMENTS_READY`는 조각을 모두 넣었다는 뜻이고, `MSE_NEED_KEY_OBSERVED 0x00000000`은 Windows의 키 요청 콜백을 확인했다는 뜻입니다.
3. `WAIT_LICENSE_CHALLENGE`는 PlayReady가 서버에 보낼 요청을 생성했는지 확인하는 단계입니다. `LICENSE_ACCEPTED`는 Windows의 새 라이선스 수락 이벤트입니다. 콜백을 기다리는 동안 진행 창을 닫으면 시험을 취소합니다.

Windows는 `%LOCALAPPDATA%\NetflixRT-PlayReady-Test`를 시험 저장소로 사용합니다. 앱은 요청이 생성되면 Microsoft 공식 서버에 비영구 테스트 라이선스를 요청합니다. 첫 창에서 **아니요**를 누르면 이전 기본 CENC 스트리밍 설정, 초기화 데이터 단독 시험, SuperSpeedway 파일 시험을 선택할 수 있습니다. [공식 테스트 라이선스 서버](https://learn.microsoft.com/playready/advanced/testservers/playready-test-server-service)

## 다음 진단 — Windows 추적 공급자 확인

두 설정에서 재현된 `0xC00D715B`만으로는 Windows가 어느 구성 요소를 거절했는지 알 수 없습니다. Surface RT의 명령 프롬프트(`cmd`)에서 아래 조회를 한 번 실행해 미디어 관련 ETW 공급자가 표시되는지 확인합니다. 이 명령은 공급자 목록을 조회합니다. SDK 설치와 진단 EXE 재실행은 필요 없습니다. [Microsoft 공급자 조회 명령](https://learn.microsoft.com/windows-server/administration/windows-commands/logman-query)

```bat
logman query providers | findstr /i /l /c:"MediaFoundation" /c:"Media Foundation" /c:"MediaProtection" /c:"Media Protection" /c:"PlayReady"
```

사용자 Surface RT의 `6.3.9600` 명령 프롬프트에서 `Microsoft-Windows-MediaFoundation-Platform`과 `Microsoft-Windows-MediaFoundation-PlayAPI`를 확인했습니다. 두 공급자가 등록되어 있음을 확인한 단계이며 추적 결과는 아래 시험에서 확인합니다. [Microsoft ETW 개요](https://learn.microsoft.com/windows/win32/etw/about-event-tracing)

## 실기기 오류 추적

1. Surface RT에서 **Windows PowerShell을 관리자 권한으로 실행**하고 아래 블록을 통째로 붙여 넣습니다. 두 공급자만 대상으로 최대 16MB의 임시 순환 로그를 시작합니다. [Microsoft 추적 세션 권한](https://learn.microsoft.com/windows/win32/etw/controlling-event-tracing-sessions) · [Microsoft 추적 시작 옵션](https://learn.microsoft.com/windows-server/administration/windows-commands/logman-create-trace)
2. `Run DesktopLicense from Explorer`가 표시되면 평소처럼 탐색기에서 기존 `NetflixRT.DesktopLicense.exe`를 열고 **예**를 누릅니다. 결과 창이 뜨면 PowerShell 창에서 Enter를 눌러 추적을 끝냅니다.
3. `Count`와 `Name` 표만 공유합니다. `Name`에는 공급자, 이벤트 ID, 수준이 차례로 표시됩니다. `NO_READABLE_EVENTS`가 나오면 아래 ETL 재확인 절차를 사용합니다. `NO_MEDIA_EVENTS`나 다른 명령 오류는 해당 결과를 공유합니다. 원본 ETL은 기기의 임시 폴더에 보관합니다. [Microsoft ETL 읽기 안내](https://learn.microsoft.com/powershell/module/microsoft.powershell.diagnostics/get-winevent?view=powershell-5.1)

```powershell
& {
    $providers = @{
        ([guid]'bc97b970-d001-482f-8745-b8d7d5759f99') = 'Platform'
        ([guid]'b65471e1-019d-436f-bc38-e15fa8e87f53') = 'PlayAPI'
    }
    $session = "NetflixRTMedia-$PID"
    $folder = Join-Path $env:TEMP ("NetflixRT-Media-" + [guid]::NewGuid().ToString('N'))
    $null = New-Item -ItemType Directory -Path $folder -ErrorAction Stop
    $providerFile = Join-Path $folder 'providers.txt'
    $traceFile = Join-Path $folder 'media.etl'
    $providers.Keys | ForEach-Object { '{0} 0xFFFFFFFF 5' -f $_.ToString('B') } |
        Set-Content -LiteralPath $providerFile -Encoding ASCII -ErrorAction Stop

    logman.exe create trace $session -pf $providerFile -o $traceFile -f bincirc -max 16 -ets
    if ($LASTEXITCODE -ne 0) { throw 'TRACE_START_FAILED' }

    try {
        $null = Read-Host 'Run DesktopLicense from Explorer. When the result appears, press Enter here'
    } finally {
        logman.exe stop $session -ets
        if ($LASTEXITCODE -ne 0) { throw 'TRACE_STOP_FAILED' }
    }

    $etl = Get-ChildItem -LiteralPath $folder -Filter '*.etl' | Select-Object -First 1
    if (-not $etl) { throw 'ETL_NOT_FOUND' }

    try {
        $records = Get-WinEvent -Path $etl.FullName -Oldest -ErrorAction Stop
    } catch {
        if ($_.FullyQualifiedErrorId -notlike 'NoMatchingEventsFound,*') { throw }
        'NO_READABLE_EVENTS'
        return
    }

    $events = @($records |
        Where-Object { $_.ProviderId -and $providers.ContainsKey($_.ProviderId) } |
        Select-Object @{Name = 'Provider'; Expression = { $providers[$_.ProviderId] }}, Id, Level)
    if ($events.Count -eq 0) { 'NO_MEDIA_EVENTS'; return }
    $events | Group-Object Provider, Id, Level -NoElement | Format-Table Count, Name -AutoSize
}
```

## 기존 ETL 다시 읽기

실기기에서 `tracerpt` 변환이 성공했고 `TRACERPT_RECORDS 1` 및 `NO_MEDIA_EVENTS`를 확인했습니다. 읽힌 레코드 하나는 `Platform`이나 `PlayAPI`로 집계되지 않았습니다. 이 결과로는 `0xC00D715B`가 발생한 구성 요소를 특정할 수 없습니다. [실기기 기록](CHECKPOINT.md#다음-게이트)

Surface RT의 ARM32 PowerShell 7.1.7에서 `logman`은 시작과 종료에 성공했고 `Get-WinEvent`는 이벤트를 반환하지 않았습니다. 아래 블록은 `NetflixRT-Media-*` 폴더에 가장 최근에 저장된 ETL을 Windows의 `tracerpt`로 다시 읽습니다. EXE를 다시 실행할 필요는 없습니다. `TRACERPT_RECORDS`에는 추적 자체의 기록도 포함될 수 있습니다. 이 줄과 `Count` 표 또는 오류 코드만 공유합니다. ETL과 XML은 기기의 임시 폴더에 보관합니다. [Microsoft tracerpt 명령](https://learn.microsoft.com/windows-server/administration/windows-commands/tracerpt)

```powershell
& {
    $converter = Get-Command tracerpt.exe -CommandType Application -ErrorAction SilentlyContinue
    if (-not $converter) { 'TRACERPT_NOT_FOUND'; return }
    $etl = Get-ChildItem -LiteralPath $env:TEMP -Directory -Filter 'NetflixRT-Media-*' |
        ForEach-Object { Get-ChildItem -LiteralPath $_.FullName -File -Filter '*.etl' } |
        Sort-Object LastWriteTime -Descending | Select-Object -First 1
    if (-not $etl) { 'ETL_NOT_FOUND'; return }

    $dump = Join-Path $etl.DirectoryName 'trace-detail.xml'
    & $converter.Source $etl.FullName -lr -of XML -o $dump -y
    if ($LASTEXITCODE -ne 0) { "TRACERPT_EXIT $LASTEXITCODE"; return }

    $trace = New-Object System.Xml.XmlDocument
    try {
        $trace.Load($dump)
    } catch {
        'TRACERPT_XML_READ_FAILED'
        return
    }
    $systems = $trace.SelectNodes("//*[local-name()='Event']/*[local-name()='System']")
    "TRACERPT_RECORDS $($systems.Count)"
    $mediaEvents = @(foreach ($system in $systems) {
        $provider = $system.SelectSingleNode("*[local-name()='Provider']")
        if (-not $provider) { continue }
        $guid = $provider.GetAttribute('Guid').Trim([char[]]'{}')
        $name = $provider.GetAttribute('Name')
        if ($guid -eq 'bc97b970-d001-482f-8745-b8d7d5759f99' -or $name -eq 'Microsoft-Windows-MediaFoundation-Platform') {
            $label = 'Platform'
        } elseif ($guid -eq 'b65471e1-019d-436f-bc38-e15fa8e87f53' -or $name -eq 'Microsoft-Windows-MediaFoundation-PlayAPI') {
            $label = 'PlayAPI'
        } else {
            continue
        }
        [pscustomobject]@{
            Provider = $label
            Id = $system.SelectSingleNode("*[local-name()='EventID']").InnerText -as [int]
            Level = $system.SelectSingleNode("*[local-name()='Level']").InnerText -as [int]
        }
    })
    if ($mediaEvents.Count -eq 0) { 'NO_MEDIA_EVENTS'; return }
    $mediaEvents | Group-Object Provider, Id, Level -NoElement | Format-Table Count, Name -AutoSize
}
```

## IE11 독립 비교 시험

같은 Surface RT 8.1에서 Microsoft 공식 보호 샘플을 `com.microsoft.playready`로 재생하는 것이 비교 시험의 기준입니다. 이미 설치된 Venetium이나 Varan에서도 이 조건을 충족하면 해당 결과를 쓸 수 있습니다. Venetium의 H.264 디코딩은 문서에 명시돼 있습니다. 두 포트의 공개 자료에서 PlayReady 지원은 확인되지 않았습니다. [Venetium 미디어 기능](https://github.com/hamed7ir/venetium/blob/121569d6471d55556488173433772d2ae77797e5/README.md) · [Varan UXP 미디어 빌드](https://github.com/hamed7ir/varan-uxp/blob/7d45b4f0d3669e56a715cf9a998689dcbdac8eed/dom/media/moz.build)

IE11은 Windows RT 8.1 기본 브라우저이며 DASH-IF `dash.js` v2.9.3에는 IE11의 EME 호환 코드가 있습니다. Cloud에서는 구형 재생기 페이지 접속이 차단됐고 샘플 MPD 응답과 공식 라이선스 서버의 CORS 사전 요청 응답은 확인했습니다. 재생기 페이지와 실제 보호 재생은 RT에서 확인해야 합니다. [DASH-IF의 배포 재생기 안내](https://github.com/Dash-Industry-Forum/dash.js/blob/acda4c40379efe3418d091ad07a675353f884699/README.md#using-dashjs) · [IE11 호환 소스](https://github.com/Dash-Industry-Forum/dash.js/blob/acda4c40379efe3418d091ad07a675353f884699/src/streaming/protection/models/ProtectionModel_3Feb2014.js#L297-L310)

1. Surface RT에서 **Internet Explorer 11** 또는 시험하려는 브라우저로 재생기 페이지를 엽니다. 페이지가 열리지 않으면 브라우저 이름과 메시지를 기록합니다. [DASH-IF v2.9.3 재생기](https://reference.dashif.org/dash.js/v2.9.3/samples/dash-if-reference-player/index.html)
2. 상단 URL 입력란에 `https://test.playready.microsoft.com/media/profficialsite/tearsofsteel_4k.ism/manifest.mpd`를 넣습니다. [Microsoft PlayReady 2.0+ 샘플](https://learn.microsoft.com/playready/advanced/testcontent/playready-2x-test-content#tears-of-steel---4k-content)
3. **DRM Options**에서 `com.microsoft.playready`를 선택하고 **License URL**에 `https://test.playready.microsoft.com/service/rightsmanager.asmx?cfg=(persist:false,sl:150)`를 넣은 뒤 **Load**를 누릅니다. [Microsoft 시험 라이선스 서버](https://learn.microsoft.com/playready/advanced/testservers/playready-test-server-service)
4. 영상이 나오고 재생 시간이 흐르는지 확인합니다. 재생이 멈추면 처음 표시된 오류 또는 멈춘 단계를 기록합니다.

재생에 성공하면 해당 Surface RT의 브라우저 경로에서 시험 라이선스와 보호 재생이 작동함을 확인할 수 있습니다. 브라우저에서도 실패할 경우 페이지 접근, 샘플 연결, 라이선스, 재생 중 어느 단계에서 중단됐는지 확인합니다. ARM32 데스크톱 EXE의 보호 재생과 Netflix 연동은 각 검증을 통과할 때까지 보류합니다.

## 브라우저 비교 결과

세 브라우저의 Before 화면에서 DASH-IF 2.9.3, Microsoft `tearsofsteel_4k.ism/manifest.mpd`, `com.microsoft.playready` 선택을 확인했습니다. 라이선스 URL 입력란은 가로로 잘려 전체 주소를 화면으로 확인할 수 없었습니다. 결과 화면은 세 브라우저 모두 `00:00 / 12:14`에서 멈췄습니다.

| 브라우저 | 화면의 오류 | 확인 범위 |
|---|---|---|
| IE11 | Dash.js 4, `MEDIA_ERR_SRC_NOT_SUPPORTED (0x800C2EE7)` | 970 kbps 표현과 버퍼 길이 6을 표시했습니다. 라이선스 요청과 수락 여부는 미확인입니다. |
| Varan | Dash.js 24 `mediakeys is not supported` 이후 Dash.js 3 `MEDIA_ERR_DECODE (0x806E0005: EME not supported)` | Result1에서 Result2로 바뀌며 같은 시험에서 EME 미지원이 두 단계에 표시됐습니다. [Dash.js 오류 정의](https://github.com/Dash-Industry-Forum/dash.js/blob/acda4c40379efe3418d091ad07a675353f884699/src/core/errors/Errors.js#L71) |
| Venetium | Dash.js 112 `KeySystem Access Denied`, `Unsupported keySystem or supportedConfigurations` | 재생기가 요청한 키 시스템 또는 구성에 대한 브라우저 접근 요청이 거절됐습니다. [Dash.js 오류 정의](https://github.com/Dash-Industry-Forum/dash.js/blob/acda4c40379efe3418d091ad07a675353f884699/src/streaming/protection/errors/ProtectionErrors.js#L92) |

추가로 확인할 지점은 IE11의 라이선스 HTTP 요청 여부입니다. `0x800C2EE7`의 하위 코드는 WinINet의 이름 확인 실패 코드 `12007`과 일치합니다. 현재 화면으로는 실패한 호스트나 요청을 특정할 수 없습니다. IE11에서 F12의 **네트워크** 기록을 시작하고 **License URL**에 위의 전체 주소를 다시 넣은 뒤 **Load**를 한 번 눌러 `rightsmanager.asmx`로 보낸 **POST**가 있는지 확인합니다. 나타나면 HTTP 상태 또는 네트워크 오류 코드만 기록합니다. 브라우저 기록에 나타나는 HTTP 요청이 확인 범위입니다. [Microsoft WinINet 오류 목록](https://learn.microsoft.com/windows/win32/wininet/wininet-errors#error_internet_name_not_resolved)

### IE11 콘솔 확인 결과

- 콘솔에서 MPD 파싱과 `KeySystem Access Granted (com.microsoft.playready)`를 확인했습니다. 중복 `initData` 경고는 DASH-IF가 세션에 보관된 초기화 데이터와 비교한 결과입니다. [DASH-IF 중복 검사](https://github.com/Dash-Industry-Forum/dash.js/blob/acda4c40379efe3418d091ad07a675353f884699/src/streaming/protection/controllers/ProtectionController.js#L726-L737) · [IE11용 세션의 초기화 데이터 목록](https://github.com/Dash-Industry-Forum/dash.js/blob/acda4c40379efe3418d091ad07a675353f884699/src/streaming/protection/models/ProtectionModel_3Feb2014.js#L97-L103)
- 영상·음성 초기화 및 미디어 조각 다운로드 완료와 `loadedmetadata`를 확인했습니다. CORS 안내(`SEC7118`) 이후 해당 미디어 조각의 로드 완료가 기록됐습니다. `0x800C2EE7`이 먼저 발생했고 소스 버퍼 제거 실패는 그 뒤에 기록됐습니다.
- 라이선스 요청의 관찰에는 F12 **네트워크** 탭의 기록이 필요합니다. 왼쪽의 전파 모양 아이콘을 선택해 기록을 시작한 뒤 재생기에서 **Load**를 누릅니다. `rightsmanager.asmx`의 **POST** 줄과 상태 또는 해당 줄의 부재를 기록합니다. [DASH-IF의 라이선스 HTTP 요청 코드](https://github.com/Dash-Industry-Forum/dash.js/blob/acda4c40379efe3418d091ad07a675353f884699/src/streaming/protection/controllers/ProtectionController.js#L651-L696)

### IE11 네트워크 확인 결과

F12 기록에는 HTTPS `GET` 12개가 표시됐고 모두 HTTP `200`을 반환했습니다. 대상은 MPD와 영상·음성의 초기화 및 미디어 조각입니다. `rightsmanager.asmx`의 `POST`는 표시되지 않았습니다. DASH-IF에서 시험 라이선스 요청이 관찰되기 전에 재생이 실패했으며, PlayReady 내부 통신과 중단 원인은 미확인입니다. [실기기 기록](CHECKPOINT.md#다음-게이트)

IE11은 시험한 세 브라우저 중 `com.microsoft.playready` 접근을 승인한 경로였습니다. Varan은 현재 시험에서 EME 미지원, Venetium은 키 시스템 또는 구성 접근 거절을 보고했습니다. 해당 브라우저에서 공식 샘플을 다시 비교하려면 EME와 해당 PlayReady 구성의 지원을 보여 주는 빌드나 결과가 필요합니다. [Microsoft PlayReady 키 시스템](https://learn.microsoft.com/playready/overview/key-system-strings)

### 키 세션과 라이선스 이벤트 확인

VLC의 비보호 재생과 Windows RT의 기본 비디오 앱에서 같은 MPD 및 공식 시험 라이선스를 사용한 보호 재생은 구분합니다. 이 샘플에 공식 라이선스를 요청할 수 있는 RT용 VLC 또는 기본 비디오 앱 경로는 확인하지 못했습니다. Microsoft가 별도로 문서화한 Windows 8.1 Store 앱용 PlayReady SDK와 샘플은 비교군 후보입니다. 실제로 설치하고 시험할 수 있는 패키지는 미확인입니다. Microsoft의 Windows UWP 샘플은 실행 요건이 Windows 10입니다. [Windows 8.1 Store 예제](https://learn.microsoft.com/previous-versions/windows/apps/dn468984(v=ieb.10)) · [Microsoft UWP 샘플 실행 요건](https://github.com/microsoft/Windows-universal-samples/tree/main/Samples/PlayReady)

현재 RT에서 가능한 확인은 IE11 재생기 **Show Options → Debug → Log Level → DEBUG**로 바꾸고 F12 **콘솔**을 열어 기존 샘플을 한 번 로드하는 것입니다. `DRM: Session created.`, `DRM: onKeyMessage`, `DRM: Key added.`의 표시 여부를 각각 기록합니다. 앞서 받은 INFO 수준의 콘솔에는 이 DEBUG 이벤트가 표시되지 않습니다. 공유할 값은 세 줄의 표시 여부와 오류 코드입니다. 세션 ID와 메시지 본문은 수집하지 않습니다. [세션 생성 로그](https://github.com/Dash-Industry-Forum/dash.js/blob/acda4c40379efe3418d091ad07a675353f884699/src/streaming/protection/models/ProtectionModel_3Feb2014.js#L231-L233) · [키 메시지 로그](https://github.com/Dash-Industry-Forum/dash.js/blob/acda4c40379efe3418d091ad07a675353f884699/src/streaming/protection/controllers/ProtectionController.js#L516-L517) · [키 추가 로그](https://github.com/Dash-Industry-Forum/dash.js/blob/acda4c40379efe3418d091ad07a675353f884699/src/streaming/protection/models/ProtectionModel_3Feb2014.js#L348-L350)

실기기 DEBUG 화면에서 `Session created`와 `onNeedKey`를 확인했습니다. 초기화 및 미디어 조각은 버퍼에 들어갔고 `currentTime`은 `0`인 채 `0x800C2EE7`이 발생했습니다. `onKeyMessage`와 `Key added`는 공유된 화면에 나타나지 않았습니다. 앞서 확인한 F12 네트워크 기록에서도 라이선스 POST가 미관찰이므로 DASH-IF가 시험 라이선스를 요청하거나 취득한 근거는 확보되지 않았습니다. PlayReady 내부에서 중단된 원인은 미확인입니다. [실기기 기록](CHECKPOINT.md#다음-게이트)

Venetium에서 키 시스템 접근이 거절된 재현 절차는 사용자가 프로젝트 Issue에 등록했습니다. [Venetium Issue #10](https://github.com/hamed7ir/venetium/issues/10)

### 기존 Windows DNS 기록 확인

Microsoft 문서에 따르면 PlayReady 클라이언트는 라이선스 사용 전에 기기 초기화 통신이 필요할 수 있습니다. IE11 오류 `0x800C2EE7`의 하위 코드 `12007`은 WinINet의 이름 확인 실패 코드와 일치합니다. 어느 호스트에서 실패했는지와 초기화가 원인인지는 미확인입니다. [PlayReady 초기화](https://learn.microsoft.com/playready/overview/initialization) · [WinINet 오류 코드](https://learn.microsoft.com/windows/win32/wininet/wininet-errors#error_internet_name_not_resolved)

Surface RT에서 PowerShell로 아래 블록을 실행합니다. 이전 IE11 DEBUG 기록의 시각인 **2026-12-06 11:53:44 KST** 전후 2분에 기록된 시스템 DNS 시간 초과 이벤트 `1014`만 읽습니다. 출력은 이벤트 수와 Microsoft 도메인으로 제한합니다. `DNS_TIMEOUTS 0`은 이 시간 범위에 해당 이벤트가 기록되지 않았다는 뜻입니다. 이벤트가 있으면 재생 오류 시각과 비교합니다.

사용자 Surface RT의 관리자 권한 PowerShell 7.1.7에서 `DNS_TIMEOUTS 0`이 나왔습니다. 지정한 시간에 시스템 DNS 시간 초과 이벤트 `1014`는 없었고, IE11 오류를 일으킨 호스트나 실패 단계는 미확인입니다. [실기기 기록](CHECKPOINT.md#다음-게이트)

```powershell
& {
    $trialTime = [DateTimeOffset]::Parse('2026-12-06T11:53:44+09:00').LocalDateTime
    $filter = @{
        LogName = 'System'
        ProviderName = 'Microsoft-Windows-DNS-Client'
        Id = 1014
        StartTime = $trialTime.AddMinutes(-2)
        EndTime = $trialTime.AddMinutes(2)
    }
    try {
        $records = @(Get-WinEvent -FilterHashtable $filter -ErrorAction Stop)
    } catch {
        if ($_.FullyQualifiedErrorId -like 'NoMatchingEventsFound*') {
            'DNS_TIMEOUTS 0'
        } else {
            'DNS_LOG_READ_FAILED'
        }
        return
    }

    "DNS_TIMEOUTS $($records.Count)"
    foreach ($record in $records) {
        $eventXml = [xml]$record.ToXml()
        $query = $eventXml.SelectSingleNode("//*[local-name()='EventData']/*[local-name()='Data'][@Name='QueryName']")
        if ($query -and $query.InnerText -match '^(?:[a-z0-9-]+\.)*(?:microsoft\.com|windowsmedia\.com)\.?$') {
            'MICROSOFT_DNS_TIMEOUT {0:HH:mm:ss zzz} {1}' -f $record.TimeCreated, $query.InnerText
        }
    }
}
```
