# 사용 가이드

## 빠른 시작

### 1. 에뮬레이터 실행

```powershell
.\build\src\App\Release\CameraEmulator.exe
```

### 2. 설정

1. **Camera Count**: `16` 선택 (드롭다운)
2. **Sample File**: `Browse...` 클릭하여 15초 MP4 파일 선택
3. **Start Emulator** 클릭

### 3. NVR에서 카메라 등록

#### 방법 A: ONVIF 자동검색 (권장)

1. NVR 설정 → 카메라 관리
2. "ONVIF 자동검색" 클릭
3. 16대의 가짜 카메라가 목록에 표시됨
4. 원하는 카메라 선택 → 등록

#### 방법 B: RTSP 수동등록

1. NVR 설정 → 카메라 추가
2. RTSP URL 입력:
   ```
   rtsp://192.168.1.100:8501/stream1
   ```
   (IP는 에뮬레이터가 실행 중인 PC IP로 변경)
3. 연결 테스트 → 등록

---

## 상세 사용법

### 샘플 영상 파일 준비

**요구사항**:
- 길이: 정확히 15초 (권장)
- 포맷: MP4, H.264, MKV
- 해상도: 1920x1080 (Main), 640x430 (Sub)
- 코덱: H.264 baseline profile

**FFmpeg로 샘플 생성**:
```powershell
# 실제 카메라 영상에서 15초 추출
ffmpeg -i input.mp4 -t 15 -c copy sample_15s.mp4

# 재인코딩 (H.264 baseline)
ffmpeg -i input.mp4 -t 15 -c:v libx264 -profile:v baseline `
  -preset fast -crf 23 -c:a aac sample_15s.mp4
```

### 카메라 개수 선택

| 개수 | ONVIF 포트 범위 | RTSP 포트 범위 | 권장 시나리오 |
|-----|----------------|---------------|-------------|
| 16  | 8001-8016      | 8501-8516     | 기본 테스트 |
| 32  | 8001-8032      | 8501-8532     | 중간 부하 |
| 64  | 8001-8064      | 8501-8564     | 고부하 테스트 |
| 128 | 8001-8128      | 8501-8628     | 최대 부하 (PC 사양 주의) |

### 네트워크 설정

#### IP 주소 확인

```powershell
ipconfig
```

출력에서 "IPv4 주소" 확인 (예: 192.168.1.100)

#### 방화벽 설정

Windows Defender 방화벽에서 포트 허용:

```powershell
# 관리자 권한 PowerShell에서
New-NetFirewallRule -DisplayName "Camera Emulator ONVIF" `
  -Direction Inbound -Protocol TCP -LocalPort 8000-8128 -Action Allow

New-NetFirewallRule -DisplayName "Camera Emulator RTSP" `
  -Direction Inbound -Protocol TCP -LocalPort 8500-8628 -Action Allow

New-NetFirewallRule -DisplayName "Camera Emulator WS-Discovery" `
  -Direction Inbound -Protocol UDP -LocalPort 3702 -Action Allow
```

---

## NVR별 등록 방법

### 일반적인 ONVIF NVR

1. **자동검색**:
   - 설정 → 카메라 관리 → 자동검색
   - "ONVIF" 프로토콜 선택
   - 검색 실행
   - 발견된 카메라 선택 → 추가

2. **수동등록** (ONVIF):
   - 카메라 추가 → 수동
   - IP: `192.168.1.100` (에뮬레이터 PC IP)
   - 포트: `8001` (카메라 1번 ONVIF 포트)
   - 프로토콜: ONVIF
   - 사용자/암호: (비워두거나 임의 값)

3. **수동등록** (RTSP):
   - 카메라 추가 → 커스텀
   - RTSP URL: `rtsp://192.168.1.100:8501/stream1`

### 특정 NVR 예시

#### Hikvision NVR
- 설정 → 카메라 관리 → IP 카메라
- "온라인 장치" → ONVIF 검색
- 장치 선택 → 추가

#### Dahua NVR
- 설정 → 카메라 → 등록
- "자동 검색" 또는 "수동 추가"
- 프로토콜: ONVIF

---

## 상태 확인

### 에뮬레이터 UI

**Status 영역**:
```
Running
Cameras: 16
ONVIF Ports: 8001 - 8016
RTSP Ports: 8501 - 8516
```

**Log 영역**:
```
2026-01-16 14:30:00 [INFO] Emulator started with 16 cameras
2026-01-16 14:30:05 [INFO] WS-Discovery started
2026-01-16 14:30:10 [DEBUG] ONVIF SOAP request: GetDeviceInformation
2026-01-16 14:30:11 [DEBUG] RTSP session connected: /stream1
```

### 로그 파일

```powershell
# 로그 실시간 모니터링
Get-Content emulator.log -Wait

# 특정 카메라 로그만
Select-String -Path emulator.log -Pattern "cam 5"

# 에러만 필터
Select-String -Path emulator.log -Pattern "\[ERROR\]"
```

### 네트워크 확인

```powershell
# 포트 리스닝 확인
netstat -ano | Select-String ":8001|:8501|:3702"

# 출력 예시:
# TCP    0.0.0.0:8001           0.0.0.0:0              LISTENING       12345
# TCP    0.0.0.0:8501           0.0.0.0:0              LISTENING       12345
# UDP    0.0.0.0:3702           *:*                                    12345
```

---

## 문제 해결

### 에뮬레이터가 시작되지 않음

**증상**: "Start Emulator" 클릭 후 오류

**원인 및 해결**:

1. **샘플 파일 없음**
   - 에러: "Please select a sample video file first."
   - 해결: Browse 버튼으로 파일 선택

2. **포트 이미 사용 중**
   - 로그: "Failed to bind port 8001"
   - 해결: 
     ```powershell
     # 포트 사용 프로세스 확인
     netstat -ano | Select-String "8001"
     # 프로세스 종료
     Stop-Process -Id <PID>
     ```

3. **방화벽 차단**
   - 해결: Windows Defender 방화벽에서 포트 허용

### NVR에서 카메라가 검색되지 않음

**자동검색 실패**:

1. **같은 네트워크 확인**
   - NVR과 에뮬레이터 PC가 같은 서브넷에 있어야 함
   - 예: 둘 다 192.168.1.x

2. **UDP 3702 방화벽 확인**
   ```powershell
   Test-NetConnection -ComputerName 239.255.255.250 -Port 3702
   ```

3. **멀티캐스트 활성화**
   - 네트워크 어댑터 설정 → IGMP 활성화

**수동등록 실패**:

1. **IP/포트 확인**
   - 에뮬레이터 PC의 정확한 IP 사용
   - 포트: ONVIF는 8001~, RTSP는 8501~

2. **연결 테스트**
   ```powershell
   # ONVIF 포트 테스트
   Test-NetConnection -ComputerName 192.168.1.100 -Port 8001
   
   # RTSP 포트 테스트
   Test-NetConnection -ComputerName 192.168.1.100 -Port 8501
   ```

### 스트림이 재생되지 않음

**증상**: 카메라는 등록되었지만 영상이 안 나옴

**원인 및 해결**:

1. **샘플 파일 포맷 문제**
   - FFmpeg로 H.264 baseline으로 재인코딩
   - 코덱: `ffmpeg -i input.mp4 -vcodec h264 -acodec aac output.mp4`

2. **RTSP 세션 로그 확인**
   - 로그에서 "RTSP session connected" 확인
   - 없으면 RTSP 서버 시작 실패

3. **NVR 코덱 지원 확인**
   - NVR이 H.264/H.265를 지원하는지 확인

---

## 고급 사용

### 다중 에뮬레이터 실행

**시나리오**: 128개 이상 카메라 필요

```powershell
# 첫 번째 인스턴스 (카메라 1-64)
# PortPlan(8000, 8500)

# 두 번째 인스턴스 (카메라 65-128)
# PortPlan(9000, 9500) 로 코드 수정 후 별도 실행
```

### 프로파일 커스터마이즈

`VirtualCamera.cpp`에서 프로파일 수정:

```cpp
// Main 프로파일 변경
main_profile.width = 3840;   // 4K
main_profile.height = 2160;
main_profile.fps = 60;

// Sub 프로파일 변경
sub_profile.width = 1280;
sub_profile.height = 720;
```

재빌드 필요:
```powershell
cmake --build . --config Release
```

### 성능 모니터링

```powershell
# CPU/메모리 사용량
Get-Process CameraEmulator | Format-List *

# 실시간 모니터링
while ($true) {
    Get-Process CameraEmulator | Select-Object CPU, WS
    Start-Sleep -Seconds 1
}
```

---

## FAQ

**Q: 최대 몇 대까지 지원하나요?**

A: 이론상 128대까지 가능하지만, PC 사양에 따라 다릅니다. 일반 PC에서는 64대 권장.

**Q: 샘플 영상이 꼭 15초여야 하나요?**

A: 아니요, 다른 길이도 가능하지만 15초가 테스트에 적당합니다.

**Q: 오디오 트랙이 필수인가요?**

A: 아니요, 비디오 트랙만 있어도 됩니다.

**Q: PTZ 제어가 가능한가요?**

A: 현재 버전(P0)에서는 지원하지 않습니다.

**Q: 여러 NVR에서 동시에 접속 가능한가요?**

A: 네, RTSP 세션은 독립적이므로 가능합니다.

**Q: 에뮬레이터 없이 CLI로 실행 가능한가요?**

A: 현재는 GUI만 지원합니다. 헤드리스 모드는 P1 계획입니다.

---

## 참고 링크

- [README.md](README.md) - 프로젝트 개요
- [BUILD.md](BUILD.md) - 빌드 가이드
- [PRD.md](PRD.md) - 제품 요구사항
