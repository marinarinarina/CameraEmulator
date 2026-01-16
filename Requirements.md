

## 0. 문서 정보

- 제품명: RTSP/ONVIF Camera Emulator for NVR Registration
- 실행 환경: Windows 11 x64
- 구현 언어: C++ 20
- UI 라이브러리: wxWidgets 3.2.7
- RTSP 서버: live555
- 미디어 처리: FFmpeg
- 개발환경: visual studio 2022(msbuild)
- 
    
- 대상 NVR 특징(연동 전제):
    - ONVIF 자동검색(WS-Discovery + RTSP 수동등록을 사용
    - ONVIF로 device/프로필(streamList 최대 2개)을 얻고, 실제 스트림 연결은 저장된 RTSP 포트/경로 기반으로 수행
    - RTSP URI가 입력되어도 path만 추출하여 `/stream1`, `/stream2` 형태로 사용

---

## 1. 목적 및 범위

### 1.1 목적

본 에뮬레이터는 NVR 성능/안정성 테스트를 위해 **가짜 카메라를 NVR이 “검색하고 등록”할 수 있게 하고**, 등록 후 **15초 샘플 영상 스트림을 무한 반복 송출**하는 최소 기능을 제공한다.

### 1.2 범위(포함)

- NVR의 **ONVIF 자동검색으로 가짜 카메라 발견** 가능
- NVR의 **RTSP 수동등록으로 가짜 카메라 등록** 가능
- 등록 후 **RTSP 스트림(`/stream1`, `/stream2`) 송출**(15초 샘플 영상 무한 반복)
- 에뮬레이터는 **요청을 보내지 않고** NVR 요청에 대해 **응답만** 수행

### 1.3 범위(제외)

- 장애 주입(끊김/지연/드랍 등)
- 헤드리스 자동화/스케줄러/고급 로그 분석
- ONVIF PTZ, 이벤트 구독, 녹화 제어 등 고급 ONVIF 기능
- 에뮬레이터에서 NVR로의 능동 요청(콜백/푸시) 기능

---

## 2. 용어

- NVR: Network Video Recorder
- ONVIF: IP 카메라 표준 프로토콜 집합
- WS-Discovery: ONVIF 장치 검색에 사용되는 UDP 기반 탐색
- RTSP: 스트리밍 세션 제어 프로토콜
- SDP: RTSP 세션 설명
- P0: 본 요구사항에서 “필수 구현 범위”

---

## 3. 시스템 컨텍스트 및 통신 방향

### 3.1 통신 방향 요구사항

- **REQ-CX-001**: 에뮬레이터는 NVR 또는 외부 시스템에 **요청을 송신하지 않는다**.
- **REQ-CX-002**: 에뮬레이터는 NVR이 보내는 요청에 대해 다음만 수행한다:
    - ONVIF 검색/질의에 대한 응답
    - RTSP 연결 요청에 대한 스트림 제공

---

## 4. 기능 요구사항 (Functional Requirements)

### 4.1 가짜 카메라 생성/노출

- **REQ-F-001**: 사용자는 가짜 카메라 개수 `N`을 선택하여 실행할 수 있어야 한다. (프리셋 16/32/64/128 포함)
- **REQ-F-002**: 각 가짜 카메라는 NVR에서 **서로 다른 장치**로 식별 가능해야 한다(고유 ID 제공).
- **REQ-F-003**: 각 가짜 카메라는 ONVIF Device 정보(제조사/모델/버전 등)를 제공해야 한다(값은 고정 문자열 가능).

### 4.2 ONVIF 자동검색(WS-Discovery) 응답

- **REQ-F-101**: 에뮬레이터는 WS-Discovery Probe 요청을 수신하면 가짜 카메라별 ProbeMatch로 응답해야 한다.
- **REQ-F-102**: ProbeMatch에는 해당 카메라의 XAddr(Device Service URL)를 포함해야 한다.
    - 형식: `http://<IP>:<ONVIF_PORT>/onvif/device_service`

### 4.3 ONVIF Device Service 최소 지원

- **REQ-F-201**: 에뮬레이터는 `GetDeviceInformation` 요청에 응답해야 한다.
- **REQ-F-202**: 에뮬레이터는 `GetCapabilities` 요청에 응답해야 한다.
- **REQ-F-203**: `GetCapabilities` 응답에는 Media 서비스 접근 정보(XAddr)가 포함되어야 한다.
    - 예: `http://<IP>:<ONVIF_PORT>/onvif/media_service` (또는 동일 엔드포인트 라우팅)

### 4.4 ONVIF Media Service 최소 지원(프로필 2개)

- **REQ-F-301**: 에뮬레이터는 `GetProfiles` 요청에 대해 **정확히 2개 프로필(Main/Sub)** 을 제공해야 한다.
- **REQ-F-302**: 에뮬레이터는 `GetStreamUri` 요청에 대해 아래 형식의 RTSP URI를 반환해야 한다.
    - Main: `rtsp://<IP>:<RTSP_PORT>/stream1`
    - Sub : `rtsp://<IP>:<RTSP_PORT>/stream2`
- **REQ-F-303**: 각 프로필에는 NVR UI 표시 및 채널 설정 저장에 필요한 메타데이터를 포함해야 한다.
    - encoding(코덱), width, height, fps, bitrate
    - 값은 “샘플 영상” 기준으로 고정 가능

### 4.5 RTSP 수동등록 호환

- **REQ-F-401**: 에뮬레이터는 아래 RTSP 경로를 반드시 제공해야 한다.
    - `/stream1`, `/stream2`
- **REQ-F-402**: NVR이 RTSP URI 전체를 입력하든 path만 사용하든(`/stream1`) 동일하게 연결 가능해야 한다.

### 4.6 RTSP 스트리밍(15초 샘플 무한 반복)

- **REQ-F-501**: 에뮬레이터는 RTSP 연결이 성립되면 15초 샘플 영상을 **무한 반복 송출**해야 한다.
- **REQ-F-502**: 스트림은 최소 “비디오 트랙”을 포함해야 한다. 오디오 트랙은 선택이다(있어도 되고 없어도 됨).
- **REQ-F-503**: 에뮬레이터는 장애 주입 없이 정상 모드에서 **임의로 세션을 끊지 않아야 한다**.

### 4.7 최소 UI(운영 제어)

- **REQ-F-601**: UI는 최소한 다음을 제공해야 한다.
    - 가짜 카메라 개수 N 선택(프리셋 포함)
    - 샘플 영상 파일 경로 선택
    - Start/Stop
    - 사용 포트 범위 표시(ONVIF/RTSP)
- **REQ-F-602**: 실행 로그는 파일 또는 콘솔에 기록되어야 한다(요청 수신/응답/RTSP 세션 연결/해제).

---

## 5. 인터페이스 요구사항 (External Interface Requirements)

### 5.1 ONVIF URI 규칙

- **REQ-I-101**: Device Service 경로는 반드시 `/onvif/device_service` 여야 한다.
- **REQ-I-102**: 포트는 `80` 또는 `사용자/프로그램이 지정한 포트`를 지원해야 한다.

### 5.2 RTSP URI/경로 규칙

- **REQ-I-201**: RTSP 경로는 반드시 `/stream1`, `/stream2`를 제공해야 한다.
- **REQ-I-202**: RTSP 포트는 카메라별로 구분 가능해야 한다(기본: 554, ONVIF가 있으면 RTSP 포트를 디바이스 값으로 덮어씀).

### 5.3 샘플 영상 스펙 반영

- **REQ-I-301**: ONVIF 프로필 메타데이터(encoding/width/height/fps/bitrate)는 샘플 영상 스펙과 일치해야 한다.

---

## 6. 비기능 요구사항 (Non-Functional Requirements)

### 6.1 안정성/성능(에뮬레이터 자체)

- **REQ-NF-101**: 목표 채널 수(예: 64 또는 128) 구성 상태에서 최소 24시간 연속 실행 동안 에뮬레이터 프로세스가 크래시 없이 동작해야 한다.
- **REQ-NF-102**: 에뮬레이터의 메모리/핸들/스레드 수는 시간에 따라 무한히 증가하지 않고 안정화되어야 한다(누수 방지).

### 6.2 로깅/진단

- **REQ-NF-201**: ONVIF 요청/응답(메서드명, 대상 카메라 ID, 결과 코드)과 RTSP 세션 이벤트(connect/disconnect)는 반드시 로그로 남아야 한다.
- **REQ-NF-202**: 오류 발생 시(포트 바인드 실패, 파일 열기 실패 등) 사용자에게 명확한 메시지를 제공해야 한다.

### 6.3 C++ Core Guidelines 준수(코딩/구현 품질 요구)

다음 항목은 “설계/구현 요구사항”으로 강제한다. (비야네 스트로스트룹 C++ Core Guidelines 취지 반영)

- **REQ-CG-001 (소유권/RAII)**: 모든 리소스(소켓, 스레드, 파일 핸들, FFmpeg 컨텍스트 등)는 **RAII**로 관리되어야 한다. 해제 누락이 없어야 한다.
- **REQ-CG-002 (raw new/delete 금지)**: 애플리케이션 코드에서 raw `new/delete` 사용을 금지한다. 동적 메모리는 표준 스마트 포인터(`std::unique_ptr`, `std::shared_ptr`) 또는 값 타입으로 관리한다.
- **REQ-CG-003 (예외 안전성)**: 자원 획득 후 예외/오류 경로에서도 누수가 없어야 한다(강한/기본 예외 보장 중 최소 기본 보장).
- **REQ-CG-004 (경계 명확화)**: 모듈 경계에서 입력 검증을 수행하고, “포트/경로/파일” 파라미터는 명확한 타입/불변 조건으로 표현한다.
- **REQ-CG-005 (스레드 안전성)**: 멀티스레드가 필요한 경우, 공유 상태는 최소화하고 불가피하면 동기화 정책을 문서화한다(데이터 레이스 금지).
- **REQ-CG-006 (오류 처리 정책)**: 네트워크/파일/FFmpeg 오류는 일관된 방식으로 처리한다(예: 오류 코드 + 로그 + 사용자 메시지). “침묵 실패” 금지.
- **REQ-CG-007 (의존성 최소화)**: 요구 범위(P0) 외 기능(장애 주입 등)을 위한 구조/추상화는 넣지 않는다. 단, 테스트 가능성을 해치지 않는 범위에서 모듈 분리는 허용한다.

---

## 7. 구성/기본값 요구사항

- **REQ-CFG-001**: 기본 스트림 경로는 `/stream1`, `/stream2`로 고정한다.
- **REQ-CFG-002**: 샘플 영상 파일 경로는 사용자가 지정할 수 있어야 한다.

---

## 8. 수용 기준 (Acceptance Criteria)

### AC-01 ONVIF 자동검색 등록

- NVR에서 ONVIF 자동검색 수행 시, 설정한 N대의 가짜 카메라가 검색 결과에 나타난다.
- 검색 결과에서 1개 카메라 선택 후 등록 시,
    - `GetDeviceInformation`, `GetCapabilities`, `GetProfiles`, `GetStreamUri` 흐름이 성공한다.
    - 프로필 2개(Main/Sub)가 표에 표시된다.

### AC-02 RTSP 수동등록

- NVR에 `rtsp://<IP>:<RTSP_PORT>/stream1` 또는 `/stream1`로 등록 시 정상 연결된다.
- 동일하게 `/stream2`도 정상 연결된다.

### AC-03 스트림 송출(무한 반복)

- NVR이 등록된 가짜 카메라에서 라이브/녹화를 수행할 때 스트림이 지속적으로 수신된다.
- 15초 샘플 영상이 반복 재생되는 것이 관찰된다(끊김/세션 종료 없이).

### AC-04 최소 기능 외 동작 없음

- 에뮬레이터는 NVR로 어떤 요청도 송신하지 않는다.
- 장애 주입/헤드리스/고급 ONVIF 기능이 없어도 위 AC를 만족한다.
