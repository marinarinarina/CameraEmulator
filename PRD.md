
# 목표 및 목적

- **목표**: NVR 성능/안정성 테스트를 위해, “실카메라 2–3대 + 가짜 카메라 N대(16/32/64/128ch)” 환경을 빠르게 구성할 수 있는 **최소 기능 RTSP/ONVIF 카메라 에뮬레이터**를 만든다.
    
- **목적**
    1. NVR이 **ONVIF 자동검색(Discovery)** 으로 가짜 카메라를 찾고, **등록**할 수 있어야 한다.
        
    2. NVR이 **RTSP 수동등록**으로도 가짜 카메라를 등록할 수 있어야 한다.
        
    3. 등록된 가짜 카메라는 **실카메라에서 추출한 15초 샘플 영상 스트림을 무한 반복 송출**해야 한다.
        
- **통신 방향(중요)**: 에뮬레이터는 **요청을 보내지 않음**. NVR이 에뮬레이터에 요청을 보내면 에뮬레이터는 **응답(ONVIF 정보/RTSP 스트림)**만 제공한다.
    
- **제품 형태**: NVR과 별도 프로세스로 동작하는 **C++ Windows 응용 프로그램**
    
    - UI: wxWidgets(간단한 실행/정지, 채널 수 설정 정도)
        
    - RTSP 서버: live555(라이브 파이브 파이브 파이브)
        
    - 샘플 영상 송출: FFmpeg(에프-에프-엠펙) + (가능하면) 재인코딩 없이 패킷화 중심
        

---

# 기능 요구사항

## FR-1. 가짜 카메라 N대 생성/노출

- 사용자는 에뮬레이터에서 **가짜 카메라 개수 N(예: 16/32/64/128)** 을 선택하고 실행할 수 있어야 한다.
    
- 각 가짜 카메라는 NVR의 검색/등록 화면에서 **서로 다른 장치**로 인식되어야 한다.
    
- 각 가짜 카메라는 다음 고정 정보를 가진다.
    
    - Device UUID(유니크 ID)
        
    - 제조사/모델/버전(문자열 고정값이면 됨)
        

> **식별 방식(필수 결정)**  
> 기본은 “동일 IP + 카메라별 포트 분리” 방식으로 한다.
> 
> - Cam i: ONVIF 포트 `8000+i`, RTSP 포트 `8500+i` (예시)
>     

## FR-2. ONVIF 자동검색(WS-Discovery) 응답

- NVR이 ONVIF 자동검색을 수행할 때, 에뮬레이터는 **WS-Discovery(더블유-에스 디스커버리) Probe**에 응답해야 한다.
    
- 각 가짜 카메라에 대해 ProbeMatch 응답에 **XAddr(Device Service URL)** 를 포함해야 한다.
    
    - 형식: `http://<IP>:<ONVIF_PORT>/onvif/device_service`
        

## FR-3. ONVIF Device Service 최소 응답

NVR이 자동검색/수동등록에서 디바이스 정보 확보를 위해 호출하는 범위만 지원한다.

- `GetDeviceInformation` 응답
    
    - 제조사/모델/펌웨어버전/시리얼번호/하드웨어ID 등(고정값 가능)
        
- `GetCapabilities` 응답
    
    - 최소한 Media 서비스 XAddr를 제공
        
        - `http://<IP>:<ONVIF_PORT>/onvif/media_service` (또는 device_service와 동일 엔드포인트로 라우팅)
            

> 주의: 에뮬레이터는 “NVR이 실제로 호출할 때만” 응답하면 된다. 불필요한 ONVIF 기능은 구현하지 않는다.

## FR-4. ONVIF Media Service 최소 응답 (Main/Sub 2개)

NVR의 “프로파일 검색/표시”를 위해 최소 2개 스트림 정보를 제공한다.

- `GetProfiles`
    
    - **프로파일 2개 고정 제공**: Main, Sub
        
- `GetStreamUri`
    
    - Main → `rtsp://<IP>:<RTSP_PORT>/stream1`
        
    - Sub → `rtsp://<IP>:<RTSP_PORT>/stream2`
        
- 각 프로파일에는 NVR UI 표시 및 채널 설정 저장에 필요한 **스펙 메타데이터**를 포함한다.
    
    - encoding(코덱), width, height, fps, bitrate
        
    - (값은 “샘플 영상” 기준으로 고정)
        
        - Main: 1920×1080, 30fps, H.264(또는 H.265 선택), bitrate≈3712kbps
            
        - Sub: 640×430, 30fps, (H.264 권장), bitrate(적정값)
            

> NVR은 streamList를 최대 2개 저장하므로, 딱 2개만 제공하면 충분.

## FR-5. RTSP 수동등록 지원

- NVR이 RTSP 수동등록으로 아래 URI를 입력했을 때 연결되어야 한다.
    
    - `rtsp://<IP>:<RTSP_PORT>/stream1`
        
    - `rtsp://<IP>:<RTSP_PORT>/stream2`
        
- NVR 내부 로직이 “URI가 와도 path만 추출”하므로, `/stream1`, `/stream2`는 반드시 지원한다.
    

## FR-6. RTSP 스트리밍(샘플 영상 15초 무한 반복)

- 가짜 카메라는 등록 후 RTSP 연결 요청에 대해 **15초 샘플 영상을 무한 루프 송출**해야 한다.
    
- 영상 소스:
    
    - 입력: 사용자가 지정한 “15초 샘플 파일”(예: mp4)
        
    - 출력:
        
        - `/stream1`(Main), `/stream2`(Sub) 각각 송출
            
- 스트림 형식(최소 요건)
    
    - 비디오 트랙은 필수
        
    - 오디오 트랙은 선택(있어도 되고 없어도 됨)
        
- 안정성
    
    - NVR이 장시간 재생/녹화해도 에뮬레이터가 중간에 세션을 끊지 않는다(장애 주입 없음)
        

> 구현 원칙: 가능한 한 **재인코딩 없이**(또는 최소) “반복 송출”을 우선한다.  
> (단, NVR 호환성을 위해 필요할 경우 H.264 baseline으로 재인코딩하는 fallback을 둔다.)

## FR-7. 최소 UI/실행 제어(wxWidgets)

- 필수 UI 항목만 제공:
    
    - 가짜 카메라 개수(N) 선택(프리셋 버튼 포함)
        
    - 샘플 영상 파일 경로 선택
        
    - Start/Stop
        
    - 현재 실행 상태(ONVIF 포트 범위, RTSP 포트 범위 표시)
        
- 로그는 최소 수준으로 콘솔/파일에 기록:
    
    - WS-Discovery 요청 수신/응답
        
    - ONVIF 요청 수신/응답(메서드명/카메라ID)
        
    - RTSP 세션 연결/해제
        

---

# 사용자 스토리: 사용자 관점에서의 요구사항을 서술합니다.

1. **QA로서 나는** NVR에서 ONVIF 자동검색을 눌렀을 때 가짜 카메라가 목록에 떠야 한다. **그래서** 실카메라 없이도 32/64/128ch 환경을 빠르게 구성할 수 있다.
    
2. **QA로서 나는** RTSP 수동등록으로도 가짜 카메라를 등록할 수 있어야 한다. **그래서** ONVIF 경로가 막히는 환경에서도 테스트를 진행할 수 있다.
    
3. **QA로서 나는** 등록된 가짜 카메라가 15초 샘플 영상을 계속 스트리밍해야 한다. **그래서** NVR의 연결/디코딩/녹화 파이프라인을 장시간 부하시킬 수 있다.
    

---

# 우선순위: 각 기능의 중요도를 설정하여 개발 순서를 정합니다.

## P0 (이번 PRD에서 **전부 필수**)

- FR-1 가짜 카메라 N대 생성/노출
    
- FR-2 WS-Discovery 응답(ONVIF 자동검색)
    
- FR-3 Device Service 최소(GetDeviceInformation, GetCapabilities)
    
- FR-4 Media Service 최소(GetProfiles, GetStreamUri / Main/Sub 2개)
    
- FR-5 RTSP 수동등록(`/stream1`, `/stream2`)
    
- FR-6 15초 샘플 영상 무한 반복 RTSP 송출
    
- FR-7 최소 UI(Start/Stop, N 선택, 샘플 파일 선택)
    

> 이번 요청대로 **P1/P2는 없음**. 장애주입/헤드리스/고급 기능은 범위 밖.

---

# 수용 기준(Acceptance Criteria): 각 기능이 충족해야 할 조건을 명시합니다.

## AC-1 ONVIF 자동검색 등록 가능

- 에뮬레이터 실행 후 NVR에서 ONVIF 자동검색을 수행하면,
    
    - 설정한 N대(16/32/64/128)의 가짜 카메라가 검색 결과에 표시된다.
        
- 검색 결과에서 1개를 선택해 등록하면,
    
    - NVR이 ONVIF 호출을 통해 제조사/모델/버전 정보를 가져오고,
        
    - Main/Sub 프로파일(최대 2개)을 UI에 표시할 수 있다.
        

## AC-2 RTSP 수동등록 가능

- 사용자가 NVR에 다음 URI를 입력해 등록하면 정상 연결된다.
    
    - `rtsp://<IP>:<RTSP_PORT>/stream1`
        
    - `rtsp://<IP>:<RTSP_PORT>/stream2`
        
- NVR이 URI 전체를 넣거나 path만 넣어도(=`/stream1`) 정상 동작한다.
    

## AC-3 스트리밍 지속성(기본 안정성)

- 가짜 카메라 32ch(또는 목표 채널 수)에서 NVR이 라이브/녹화를 수행하는 동안,
    
    - RTSP 세션이 에뮬레이터 측 원인으로 임의 종료되지 않는다.
        
- 15초 샘플 영상이 끊김 없이 반복 재생되며,
    
    - 타임스탬프/프레임 흐름이 정상으로 보인다(심각한 역행/정지 없음).
        

## AC-4 ONVIF 스펙 값 제공

- ONVIF `GetProfiles`/`GetStreamUri` 응답에 포함된 스펙(encoding/width/height/fps/bitrate)이
    
    - NVR의 프로파일 테이블에 표시되고,
        
    - 채널 설정(streamList)에 저장될 수 있다.
        
- 최소 2개 프로파일만 제공하며, NVR 저장 제한(최대 2개)과 충돌하지 않는다.
    

## AC-5 스케일(채널 수)

- 동일 PC에서 64ch(또는 목표 채널)까지 에뮬레이터가 실행되고,
    
    - NVR이 등록/연결을 시도할 수 있다.
        
- 만약 PC 자원 한계로 128ch가 어려우면,
    
    - “최대 보장 채널 수”를 문서로 명시하고(예: 64ch 보장, 128ch best-effort),
        
    - 실패 시 에뮬레이터 로그에 원인을 남긴다.
        