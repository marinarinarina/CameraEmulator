# RTSP/ONVIF Camera Emulator

NVR 성능/안정성 테스트를 위한 가짜 카메라 에뮬레이터입니다.

## 주요 기능

- **가짜 카메라 N대 생성** (16/32/64/128 선택 가능)
- **ONVIF 자동검색 지원** (WS-Discovery)
- **RTSP 수동등록 지원** (/stream1, /stream2)
- **15초 샘플 영상 무한 반복 송출**
- **Main/Sub 프로파일 2개 제공**

## 시스템 요구사항

- Windows 11 x64
- Visual Studio 2022
- vcpkg (패키지 관리)
- CMake 3.20 이상

## 의존성

- wxWidgets 3.2.7 (GUI)
- live555 (RTSP 서버)
- FFmpeg (미디어 처리)

## 빌드 방법

### 1. vcpkg 설치

```powershell
# vcpkg가 없다면 설치
git clone https://github.com/Microsoft/vcpkg.git
cd vcpkg
.\bootstrap-vcpkg.bat
.\vcpkg integrate install

# 환경변수 설정
$env:VCPKG_ROOT = "C:\path\to\vcpkg"
```

### 2. 의존성 설치

```powershell
# 프로젝트 디렉토리에서
vcpkg install wxwidgets:x64-windows
vcpkg install live555:x64-windows
vcpkg install ffmpeg:x64-windows
```

### 3. CMake 빌드

```powershell
# 프로젝트 루트에서
mkdir build
cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build . --config Release
```

### 4. Visual Studio에서 빌드 (선택)

```powershell
# CMakeLists.txt를 Visual Studio 2022에서 직접 열기
# 또는 솔루션 생성
cmake .. -G "Visual Studio 17 2022" -A x64 ^
  -DCMAKE_TOOLCHAIN_FILE="%VCPKG_ROOT%\scripts\buildsystems\vcpkg.cmake"
```

## 실행 방법

### GUI 실행

```powershell
.\build\src\App\Release\CameraEmulator.exe
```

### 사용 단계

1. **Sample File 선택**: 15초 샘플 영상 파일 선택 (MP4, H.264 등)
2. **Camera Count 선택**: 16/32/64/128 중 선택
3. **Start Emulator** 클릭
4. NVR에서 ONVIF 자동검색 또는 RTSP 수동등록 수행

### RTSP 수동등록 URI

```
rtsp://<PC_IP>:<RTSP_PORT>/stream1
rtsp://<PC_IP>:<RTSP_PORT>/stream2
```

예시 (카메라 1번):
```
rtsp://192.168.1.100:8501/stream1
rtsp://192.168.1.100:8501/stream2
```

## 포트 할당

- **ONVIF 포트**: 8001, 8002, 8003, ... (카메라 ID + 8000)
- **RTSP 포트**: 8501, 8502, 8503, ... (카메라 ID + 8500)
- **WS-Discovery**: UDP 3702 (고정)

## 테스트 실행

```powershell
cd build
ctest --output-on-failure

# 또는 직접 실행
.\tests\Release\EmuTests.exe
```

## 프로젝트 구조

```
MarinaM/
├── CMakeLists.txt          # 루트 CMake 파일
├── vcpkg.json              # vcpkg 의존성 manifest
├── src/
│   ├── Core/               # 코어 라이브러리
│   │   ├── PortPlan.*
│   │   ├── VirtualCamera.*
│   │   ├── VirtualCameraManager.*
│   │   ├── Logger.*
│   │   ├── RtspServer.*
│   │   ├── OnvifDeviceService.*
│   │   ├── OnvifMediaService.*
│   │   └── WsDiscovery.*
│   └── App/                # GUI 애플리케이션
│       ├── main.cpp
│       └── MainFrame.*
├── tests/                  # 단위 테스트
│   ├── test_main.cpp
│   ├── test_ports.cpp
│   └── test_onvif.cpp
└── README.md
```

## 아키텍처

### Core 라이브러리

- **PortPlan**: 포트 할당 계획
- **VirtualCamera**: 가상 카메라 모델
- **VirtualCameraManager**: N개 카메라 관리
- **Logger**: 로깅 (콘솔 + 파일)
- **RtspServer**: RTSP 스트리밍 서버 (live555)
- **OnvifDeviceService**: ONVIF Device Service (HTTP + SOAP)
- **OnvifMediaService**: ONVIF Media Service (프로파일 정보)
- **WsDiscovery**: ONVIF 자동검색 (UDP 3702)

### 통신 방향

에뮬레이터는 **요청을 보내지 않고**, NVR의 요청에 대해 **응답만** 제공합니다.

```
NVR ──(WS-Discovery Probe)──> Emulator
NVR <──(ProbeMatch)────────── Emulator

NVR ──(ONVIF GetDeviceInfo)──> Emulator
NVR <──(Device Info)────────── Emulator

NVR ──(ONVIF GetProfiles)────> Emulator
NVR <──(Main/Sub Profiles)──── Emulator

NVR ──(RTSP DESCRIBE)────────> Emulator
NVR <──(SDP)─────────────────── Emulator
NVR <──(H.264 Stream)────────── Emulator
```

## 구현 원칙 (C++ Core Guidelines)

- **RAII**: 모든 리소스는 객체 생명주기로 관리
- **스마트 포인터**: raw new/delete 사용 금지
- **예외 안전성**: 리소스 누수 방지
- **명확한 소유권**: unique_ptr, shared_ptr 활용
- **스레드 안전성**: 공유 상태 최소화, mutex 사용

## 로그 파일

실행 시 `emulator.log` 파일에 로그 기록됩니다.

```
2026-01-16 14:30:00 [INFO]  Application started
2026-01-16 14:30:05 [INFO]  Created 32 virtual cameras
2026-01-16 14:30:05 [INFO]  WS-Discovery started
2026-01-16 14:30:10 [DEBUG] ONVIF SOAP request: GetDeviceInformation
```

## 제한 사항

현재 버전은 **최소 기능(P0)**만 구현되었습니다:

- ✅ ONVIF 자동검색 (WS-Discovery)
- ✅ ONVIF Device/Media Service (최소 메서드)
- ✅ RTSP 스트리밍 (15초 샘플 반복)
- ❌ 장애 주입 (끊김/지연/드랍)
- ❌ PTZ 제어
- ❌ 이벤트 구독
- ❌ 헤드리스 모드

## 문제 해결

### "vcpkg not found" 오류

```powershell
$env:VCPKG_ROOT = "C:\path\to\vcpkg"
```

### "wxWidgets not found" 오류

```powershell
vcpkg install wxwidgets:x64-windows
vcpkg integrate install
```

### 포트 충돌

다른 프로그램이 8000-8128, 8500-8628 포트를 사용 중일 수 있습니다.
해당 포트를 사용하는 프로세스를 종료하거나, 코드에서 포트 범위를 변경하세요.

## 참고 문서

- [PRD.md](PRD.md) - 제품 요구사항
- [Requirements.md](Requirements.md) - 상세 요구사항
- [Roadmap.md](Roadmap.md) - 개발 로드맵

## 라이선스

내부 테스트 목적

## 연락처

QA Team
