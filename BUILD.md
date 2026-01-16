# 빌드 가이드 (상세)

## 목차

1. [개발 환경 설정](#개발-환경-설정)
2. [의존성 설치](#의존성-설치)
3. [빌드 단계](#빌드-단계)
4. [테스트 실행](#테스트-실행)
5. [디버깅](#디버깅)
6. [배포](#배포)

---

## 개발 환경 설정

### 필수 도구

| 도구 | 버전 | 다운로드 |
|-----|------|---------|
| Visual Studio 2022 | Community 이상 | https://visualstudio.microsoft.com/ |
| CMake | 3.20+ | https://cmake.org/download/ |
| vcpkg | latest | https://github.com/Microsoft/vcpkg |
| Git | 2.x | https://git-scm.com/ |

### Visual Studio 2022 설치

**필수 워크로드**:
- "C++를 사용한 데스크톱 개발"
- "CMake tools for Windows"

### vcpkg 설치

```powershell
# 1. vcpkg 클론
cd C:\
git clone https://github.com/Microsoft/vcpkg.git
cd vcpkg

# 2. 부트스트랩
.\bootstrap-vcpkg.bat

# 3. Visual Studio 통합
.\vcpkg integrate install

# 4. 환경변수 설정 (PowerShell 프로파일에 추가 권장)
[System.Environment]::SetEnvironmentVariable('VCPKG_ROOT', 'C:\vcpkg', 'User')
$env:VCPKG_ROOT = 'C:\vcpkg'
```

---

## 의존성 설치

### vcpkg로 패키지 설치

```powershell
cd C:\vcpkg

# wxWidgets (GUI 라이브러리)
.\vcpkg install wxwidgets:x64-windows

# live555 (RTSP 서버)
.\vcpkg install live555:x64-windows

# FFmpeg (미디어 처리)
.\vcpkg install ffmpeg[avcodec,avformat,avutil,swscale]:x64-windows

# doctest (테스트 프레임워크, 헤더-only이므로 CMake가 자동 다운로드)
```

설치 시간: 약 30-60분 (인터넷 속도에 따라)

### 설치 확인

```powershell
.\vcpkg list
```

출력 예시:
```
ffmpeg:x64-windows           6.0#1
live555:x64-windows          2021.08.24
wxwidgets:x64-windows        3.2.4
```

---

## 빌드 단계

### 방법 1: CMake CLI (권장)

```powershell
# 1. 프로젝트 디렉토리로 이동
cd D:\MarinaM

# 2. 빌드 디렉토리 생성
mkdir build
cd build

# 3. CMake 구성 (Release)
cmake .. -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT\scripts\buildsystems\vcpkg.cmake" `
         -DCMAKE_BUILD_TYPE=Release

# 4. 빌드
cmake --build . --config Release -j 8

# 5. 실행 파일 확인
ls .\src\App\Release\CameraEmulator.exe
```

### 방법 2: Visual Studio GUI

1. Visual Studio 2022 실행
2. "폴더 열기" → `D:\MarinaM` 선택
3. CMake가 자동으로 구성 시작
4. 상단 메뉴: `빌드` → `모두 빌드` (Ctrl+Shift+B)
5. 실행: `CameraEmulator (src\App\CameraEmulator.exe)`

### 방법 3: Visual Studio 솔루션 생성

```powershell
cd D:\MarinaM
mkdir build
cd build

cmake .. -G "Visual Studio 17 2022" -A x64 `
  -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT\scripts\buildsystems\vcpkg.cmake"

# CameraEmulator.sln 더블클릭
```

---

## 빌드 구성

### Debug vs Release

```powershell
# Debug 빌드 (디버깅 심볼 포함)
cmake .. -DCMAKE_BUILD_TYPE=Debug
cmake --build . --config Debug

# Release 빌드 (최적화)
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . --config Release
```

### 테스트 비활성화

```powershell
cmake .. -DBUILD_TESTS=OFF
```

---

## 테스트 실행

### CTest로 실행

```powershell
cd D:\MarinaM\build

# 모든 테스트 실행
ctest -C Release --output-on-failure

# Verbose 모드
ctest -C Release -V
```

### 직접 실행

```powershell
.\tests\Release\EmuTests.exe

# doctest 옵션
.\tests\Release\EmuTests.exe --list-test-cases
.\tests\Release\EmuTests.exe --test-case="PortPlan*"
```

출력 예시:
```
[doctest] doctest version is "2.4.11"
[doctest] run with "--help" for options
===============================================================================
[doctest] test cases:  12 |  12 passed | 0 failed | 0 skipped
[doctest] assertions: 45 | 45 passed | 0 failed |
[doctest] Status: SUCCESS!
```

---

## 디버깅

### Visual Studio Debugger

1. `CameraEmulator` 프로젝트를 시작 프로젝트로 설정
2. 중단점 설정 (F9)
3. 디버깅 시작 (F5)

### 로그 확인

```powershell
# 실시간 로그 모니터링
Get-Content .\emulator.log -Wait

# 특정 레벨만 필터
Select-String -Path .\emulator.log -Pattern "\[ERROR\]"
```

### 메모리 누수 검사

Visual Studio 2022 내장 도구:
- "진단 도구" 창 (Ctrl+Alt+F2)
- 메모리 사용량 프로파일러

---

## 배포

### 실행 파일 패키징

```powershell
# Release 빌드 후
cd D:\MarinaM\build\src\App\Release

# 필요한 DLL 확인
dumpbin /dependents CameraEmulator.exe

# 배포 폴더 생성
mkdir D:\MarinaM\deploy
Copy-Item CameraEmulator.exe D:\MarinaM\deploy\
Copy-Item "$env:VCPKG_ROOT\installed\x64-windows\bin\*.dll" D:\MarinaM\deploy\
```

### 설치 패키지 (선택)

CMake CPack 사용 (향후 확장):
```cmake
# CMakeLists.txt에 추가
include(CPack)
```

```powershell
cpack -C Release -G ZIP
```

---

## 문제 해결

### CMake 오류: "wxWidgets not found"

**원인**: vcpkg가 CMake toolchain에 연결되지 않음

**해결**:
```powershell
cmake .. -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT\scripts\buildsystems\vcpkg.cmake"
```

### 링크 오류: "unresolved external symbol"

**원인**: 의존성 라이브러리가 제대로 링크되지 않음

**해결**:
1. vcpkg 재설치:
   ```powershell
   vcpkg remove wxwidgets:x64-windows
   vcpkg install wxwidgets:x64-windows
   ```

2. 빌드 디렉토리 삭제 후 재구성:
   ```powershell
   Remove-Item -Recurse build
   mkdir build
   cd build
   cmake .. -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT\scripts\buildsystems\vcpkg.cmake"
   ```

### 실행 오류: "DLL not found"

**원인**: 런타임 DLL이 PATH에 없음

**해결**:
```powershell
# vcpkg bin 디렉토리를 PATH에 추가
$env:PATH += ";$env:VCPKG_ROOT\installed\x64-windows\bin"

# 또는 DLL을 실행 파일 옆에 복사
Copy-Item "$env:VCPKG_ROOT\installed\x64-windows\bin\*.dll" `
  .\build\src\App\Release\
```

### 포트 바인드 실패

**원인**: 8000-8628 포트가 이미 사용 중

**확인**:
```powershell
netstat -ano | Select-String "8000|8500|3702"
```

**해결**:
- 포트 사용 프로세스 종료
- 또는 `PortPlan.h`에서 base 포트 변경

---

## 성능 최적화

### 컴파일 시간 단축

```powershell
# 병렬 빌드 (8코어)
cmake --build . --config Release -j 8

# Ninja 빌드 시스템 사용 (선택)
cmake .. -G Ninja -DCMAKE_BUILD_TYPE=Release
ninja
```

### 증분 빌드

```powershell
# 소스 수정 후 전체 재빌드 대신
cmake --build . --config Release --target CameraEmulator
```

---

## 개발 워크플로우

### 1. 기능 추가

```powershell
# 1. 새 브랜치 생성
git checkout -b feature/new-feature

# 2. 코드 수정
# ...

# 3. 테스트 추가 (tests/ 폴더)
# ...

# 4. 빌드 & 테스트
cmake --build . --config Debug
ctest -C Debug

# 5. 커밋
git add .
git commit -m "Add new feature"
```

### 2. 코드 리뷰

- C++ Core Guidelines 준수 확인
- RAII 원칙 적용 확인
- 메모리 누수 검사

### 3. 병합

```powershell
git checkout main
git merge feature/new-feature
```

---

## 참고 자료

- [CMake 문서](https://cmake.org/documentation/)
- [vcpkg 가이드](https://vcpkg.io/en/getting-started.html)
- [wxWidgets 튜토리얼](https://docs.wxwidgets.org/3.2/)
- [live555 문서](http://www.live555.com/liveMedia/)
- [FFmpeg 가이드](https://ffmpeg.org/documentation.html)
