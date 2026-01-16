

## 전체 개발 프로세스 (TDD + 단계적 통합)

### 0) 프로젝트 뼈대 만들기

**목표:** “코드 추가하기 전에” 테스트/빌드/로그 기본 틀을 고정.

1. **Solution 구조**
    
    - `Emu.Core` (라이브러리): 포트 할당, 가상카메라 모델, ONVIF/RTSP 공용 유틸
        
    - `Emu.App` (wxWidgets GUI): Start/Stop, N 선택, 샘플 파일 선택
        
    - `Emu.Tests` (테스트 실행 파일): 단위/통합 테스트
        
2. **C++ Core Guidelines 스타일 가드레일**
    
    - raw `new/delete` 금지 (소유권은 `std::unique_ptr`/값 타입)
        
    - RAII로 소켓/스레드/FFmpeg 컨텍스트 감싸기
        
    - 에러 처리 규칙 고정: `expected<T, Err>` 스타일(직접 만들거나 `std::optional + Err`), 또는 예외는 “경계에서만” 쓰기
        
3. **테스트 프레임워크 선택(권장: 헤더-only)**
    
    - “기능마다 테스트 코드 붙이기” 목적이라서 doctest를 사용.
        

✅ 이 단계의 테스트

- 포트 할당/URI 생성 같은 순수 로직 단위 테스트부터 시작
    

예시(단위 테스트 스켈레톤):

```cpp
// Emu.Tests/test_ports.cpp
#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest.h"
#include "PortPlan.h"

TEST_CASE("PortPlan assigns stable unique ports") {
    PortPlan plan{8000, 8500};
    auto cam1 = plan.for_cam(1);
    auto cam2 = plan.for_cam(2);

    CHECK(cam1.onvif_port == 8001);
    CHECK(cam1.rtsp_port  == 8501);
    CHECK(cam2.onvif_port == 8002);
    CHECK(cam2.rtsp_port  == 8502);
    CHECK(cam1.rtsp_port != cam2.rtsp_port);
}
```

---

### 1) RTSP 수동등록 “최소 스트리밍”부터 완성

**왜 먼저?** ONVIF 없이도 NVR이 RTSP 수동등록으로 바로 붙어서 **성공/실패가 즉시 보임**.

#### 1-1) live555 RTSP 서버: `/stream1`, `/stream2` 라우팅

- 최소 요구: **NVR이 연결만 하면 됨**
    
- 스트림은 15초 샘플을 루프 송출
    

✅ 테스트(자동)

- **RTSP 서버가 뜨고**, `/stream1` 요청 시 `DESCRIBE`/`SETUP`/`PLAY`가 성공하는지 확인
    
- 이건 “단위 테스트”보다는 **통합 테스트**로 가야 함.
    

통합 테스트 아이디어(가볍게):

- 테스트 코드에서 서버를 띄우고
    
- `ffprobe`(FFmpeg 툴) 같은 외부 실행을 호출해서 3초만 받아보고 exit code 확인  
    (테스트 러너에서 외부 프로세스 호출은 실무에서 흔함)
    

✅ 테스트(수동 E2E)

- NVR에서 RTSP 수동등록:
    
    - `rtsp://<ip>:<rtsp_port>/stream1`
        
    - `rtsp://<ip>:<rtsp_port>/stream2`
        
- 라이브 화면/녹화가 정상 시작하면 1차 합격

---

### 2) ONVIF Device/Media 최소 응답 구현

**목표:** NVR의 “수동 등록 다이얼로그 프로파일 검색/표시”가 되게 만들기.

#### 2-1) HTTP 서버 + SOAP 라우팅

- `/onvif/device_service`
    
- `/onvif/media_service` (또는 동일 엔드포인트에서 액션으로 라우팅)
    

#### 2-2) P0 메서드만

- Device:
    
    - `GetDeviceInformation`
        
    - `GetCapabilities` (media XAddr 포함)
        
- Media:
    
    - `GetProfiles` (정확히 2개: Main/Sub)
        
    - `GetStreamUri` (반환: `rtsp://<ip>:<rtsp_port>/stream1|2`)
        

✅ 테스트(단위)

- “SOAP 응답 XML 생성기”는 순수 함수로 만들어서 테스트 가능
    
    - `GetProfiles` 응답에 profile 2개가 있는지
        
    - `GetStreamUri`가 포트를 제대로 박는지
        

예시:

```cpp
TEST_CASE("GetStreamUri returns stream1/stream2 with correct port") {
    OnvifMediaResponder r;
    auto xml1 = r.make_GetStreamUri_response(/*rtspPort=*/8551, /*which=*/StreamKind::Main);
    CHECK(xml1.find("rtsp://") != std::string::npos);
    CHECK(xml1.find(":8551/stream1") != std::string::npos);

    auto xml2 = r.make_GetStreamUri_response(8551, StreamKind::Sub);
    CHECK(xml2.find(":8551/stream2") != std::string::npos);
}
```

✅ 테스트(통합)

- 서버 띄우고 HTTP POST(SOAP)로 `GetProfiles` 보내서 200 OK + XML 검증  
    (C++로 직접 보내도 되고, 테스트에서 `curl` 호출해도 됨)
    

✅ 수동 E2E

- NVR 수동 등록 다이얼로그 → “프로파일 검색” 눌렀을 때
    
    - 제조사/모델/버전 뜨고
        
    - 프로파일 테이블에 Main/Sub (해상도/코덱/URI) 표시되면 합격
        

---

### 3) WS-Discovery(ONVIF 자동검색) 구현

**목표:** NVR의 ONVIF 자동검색에서 가짜 카메라가 목록에 떠야 함.

- UDP 3702 수신 → Probe 파싱 → ProbeMatch 응답
    
- 각 가상 카메라에 대해 XAddr가 달라야 함  
    (`http://<ip>:<onvif_port>/onvif/device_service`)
    

✅ 테스트(단위)

- Probe 요청을 받았을 때 응답 메시지에 XAddr 포함되는지 (문자열/필드 테스트)
    

✅ 테스트(통합)

- 테스트 코드가 UDP로 Probe를 보내고, 응답을 수신해 N개의 장치가 응답했는지 확인
    

✅ 수동 E2E

- NVR 자동검색 → N대가 검색되면 성공
    

---

## 기능을 “N대(16/32/64/128)”로 확장하는 방식

여기서 중요한 건 **카메라 1대 = ONVIF 1개 + RTSP 1개(포트 다름)** 구조를 지키는 것.

- `VirtualCamera` 객체:
    
    - `cam_id`, `onvif_port`, `rtsp_port`, `device_info`, `main_profile`, `sub_profile`
        
- `VirtualCameraManager`가 N개 생성
    
- ONVIF/Discovery/RTSP는 **cam_id로 라우팅** (포트 기반 라우팅이면 더 단순)
    

✅ 단위 테스트

- N개 생성 시 포트 충돌 없는지
    
- cam_id별로 stream uri가 올바른지
    

---

## 매 기능마다 “자동 테스트 + 수동 검증” 체크리스트

### 자동 테스트(커밋 게이트)

-  포트 할당/URI 생성 단위 테스트 통과
-  SOAP XML 생성 단위 테스트 통과
-  로컬 통합 테스트(HTTP 200 + XML 포함) 통과
-  (가능하면) RTSP 통합 테스트(ffprobe로 3초 수신) 통과

### 수동 검증(릴리즈 후보 게이트)

-  RTSP 수동등록으로 live/녹화 OK
-  프로파일 검색으로 Main/Sub 표시 OK
-  ONVIF 자동검색으로 N대 목록 표시 OK