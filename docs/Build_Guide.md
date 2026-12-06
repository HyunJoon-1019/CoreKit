# CoreKit — Build Guide

## 요구 사항

| 항목 | 최소 버전 | 비고 |
|------|----------|------|
| C++ 컴파일러 | C++17 이상 | MSVC 19.14+ / Clang 7+ / GCC 7+ |
| CMake | 3.16 이상 | |
| Git | 2.x | ThirdParty 포함된 경우 불필요 |

---

## 공통 CMake 옵션

| 옵션 | 기본값 | 설명 |
|------|--------|------|
| `CMAKE_BUILD_TYPE` | `Release` | `Debug` 또는 `Release` |
| `BUILD_TESTING` | `OFF` | `ON` 시 Google Test 기반 `CoreKitVerification` 테스트 스위트 빌드 |
| `COREKIT_EXPORT_C_ABI` | `OFF` | `ON` 시 `CoreKitC` 공유 라이브러리 추가 빌드 |

---

## Windows

### 요구 사항

- Visual Studio 2019 / 2022 (MSVC v142 이상)
- CMake 3.16 이상 (Visual Studio Installer 또는 별도 설치)
- PowerShell 5.1 이상

### 빌드 스크립트 사용 (권장)

```bat
cd C:\path\to\CoreKit

:: Release 빌드
build.bat

:: Debug 빌드
build.bat Debug

:: C-ABI 공유 라이브러리 포함 빌드
build.bat Release ON
```

### 수동 빌드

```bat
cd C:\path\to\CoreKit

:: 1. 빌드 디렉토리 생성
cmake -B Build ^
      -G "Visual Studio 17 2022" -A x64 ^
      -DCMAKE_BUILD_TYPE=Release

:: 2. 빌드
cmake --build Build --config Release --parallel

:: 3. (선택) C-ABI 공유 라이브러리
cmake -B Build ^
      -G "Visual Studio 17 2022" -A x64 ^
      -DCOREKIT_EXPORT_C_ABI=ON
cmake --build Build --config Release --parallel
```

### 빌드 결과물 위치

```
Output\windows\
├── RELEASE\
│   ├── lib\CoreKit.lib              # 정적 라이브러리 (최적화)
│   ├── lib\CoreKitC.lib             # C-ABI import 라이브러리 (옵션)
│   ├── bin\CoreKitC.dll             # C-ABI 공유 라이브러리 (옵션)
│   └── include\CoreKit\             # 배포용 헤더
└── DEBUG\
    ├── lib\CoreKit_D.lib            # 정적 라이브러리 (디버그, _D suffix)
    ├── lib\CoreKitC_D.lib           # C-ABI import 라이브러리 (옵션)
    ├── lib\CoreKit_Symbols.pdb      # 정적 라이브러리 디버그 심볼
    ├── bin\CoreKitC_D.dll           # C-ABI 공유 라이브러리 (옵션, _D suffix)
    └── include\CoreKit\             # 배포용 헤더
```

### 기존 프로젝트에 연동

#### CMake 프로젝트

```cmake
# CMakeLists.txt
add_executable(MyApp main.cpp)

target_include_directories(MyApp PRIVATE
    "path/to/Output/windows/RELEASE/include"
)
target_link_libraries(MyApp PRIVATE
    "path/to/Output/windows/RELEASE/lib/CoreKit.lib"
    # Windows 시스템 라이브러리
    ws2_32 pdh psapi dbghelp crypt32 bcrypt
    normaliz wldap32 Iphlpapi Secur32
)
```

#### Visual Studio 프로젝트 (.vcxproj)

1. **프로젝트 속성 → C/C++ → 추가 포함 디렉터리**
   ```
   path\to\Output\windows\RELEASE\include
   ```

2. **프로젝트 속성 → 링커 → 추가 라이브러리 디렉터리**
   ```
   path\to\Output\windows\RELEASE\lib
   ```

3. **프로젝트 속성 → 링커 → 추가 종속성**
   ```
   CoreKit.lib;ws2_32.lib;pdh.lib;psapi.lib;dbghelp.lib;
   crypt32.lib;bcrypt.lib;normaliz.lib;wldap32.lib;
   Iphlpapi.lib;Secur32.lib
   ```

4. **런타임 라이브러리**: `/MD` (MultiThreaded DLL) — CoreKit과 런타임 일치 필요

### 주의 사항

- 컴파일러 런타임을 `/MD`(Release) 또는 `/MDd`(Debug)로 맞춰야 합니다. CoreKit은 `/MD` CRT로 빌드됩니다.
- `_ITERATOR_DEBUG_LEVEL=0` 이 전역 설정되므로, 연동하는 앱도 동일하게 맞춰야 합니다.
- Debug 링크 시 `CoreKit.lib` 대신 **`CoreKit_D.lib`** 를 사용합니다.

---

## macOS

### 요구 사항

- Xcode Command Line Tools 14 이상
- CMake 3.16 이상 (`brew install cmake`)
- Apple Silicon(arm64) 또는 Intel(x86_64)

```bash
# Xcode Command Line Tools 설치
xcode-select --install

# CMake 설치 (Homebrew)
brew install cmake
```

### 빌드 스크립트 사용 (권장)

```bash
cd /path/to/CoreKit

# Release 빌드
./build.sh

# Debug 빌드
./build.sh Debug

# C-ABI 공유 라이브러리 포함
./build.sh Release ON
```

### 수동 빌드

```bash
cd /path/to/CoreKit

# Apple Silicon
cmake -B Build \
      -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_OSX_ARCHITECTURES=arm64

# Intel
cmake -B Build \
      -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_OSX_ARCHITECTURES=x86_64

# Universal Binary (arm64 + x86_64)
cmake -B Build \
      -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"

cmake --build Build --parallel $(sysctl -n hw.ncpu)
```

### 빌드 결과물 위치

```
Output/macos/RELEASE/
├── lib/libCoreKit.a          # 정적 라이브러리
├── bin/libCoreKitC.dylib     # C-ABI 공유 라이브러리 (옵션)
└── include/CoreKit/          # 배포용 헤더
```

### 기존 프로젝트에 연동

#### CMake 프로젝트

```cmake
add_executable(MyApp main.cpp)

target_include_directories(MyApp PRIVATE
    "path/to/Output/macos/RELEASE/include"
)
target_link_libraries(MyApp PRIVATE
    "path/to/Output/macos/RELEASE/lib/libCoreKit.a"
    # macOS 시스템 프레임워크
    "-framework CoreFoundation"
    "-framework SystemConfiguration"
    resolv
)
```

#### Xcode 프로젝트

1. **Build Settings → Header Search Paths**
   ```
   path/to/Output/macos/RELEASE/include
   ```

2. **Build Settings → Library Search Paths**
   ```
   path/to/Output/macos/RELEASE/lib
   ```

3. **Build Phases → Link Binary With Libraries**  
   `libCoreKit.a` 추가 후 `CoreFoundation.framework`, `SystemConfiguration.framework` 추가

### 주의 사항

- macOS 최소 배포 버전은 `MACOSX_DEPLOYMENT_TARGET=11.0` 이상을 권장합니다.
- ThirdParty 폴더에서 `macos_arm` / `macos_intel` 둘 다 존재합니다. CMake가 아키텍처에 따라 자동으로 선택합니다.
- Universal Binary 빌드 시 두 ThirdParty 디렉터리가 모두 필요합니다.

---

## Linux

### 요구 사항

- GCC 7+ 또는 Clang 7+
- CMake 3.16 이상
- 빌드 도구: `make` 또는 `ninja`

```bash
# Ubuntu / Debian
sudo apt-get update
sudo apt-get install -y build-essential cmake ninja-build

# CentOS / RHEL / Rocky
sudo dnf install -y gcc-c++ cmake ninja-build make

# Arch Linux
sudo pacman -S gcc cmake ninja
```

### 빌드 스크립트 사용 (권장)

```bash
cd /path/to/CoreKit

# Release 빌드
./build.sh

# Debug 빌드
./build.sh Debug

# Ninja 사용 (빠른 빌드)
./build.sh Release OFF Ninja
```

### 수동 빌드

```bash
cd /path/to/CoreKit

# Make 사용
cmake -B Build \
      -DCMAKE_BUILD_TYPE=Release
cmake --build Build --parallel $(nproc)

# Ninja 사용
cmake -B Build \
      -G Ninja \
      -DCMAKE_BUILD_TYPE=Release
ninja -C Build -j$(nproc)
```

### 빌드 결과물 위치

```
Output/linux/RELEASE/
├── lib/libCoreKit.a          # 정적 라이브러리
├── bin/libCoreKitC.so        # C-ABI 공유 라이브러리 (옵션)
└── include/CoreKit/          # 배포용 헤더
```

### 기존 프로젝트에 연동

#### CMake 프로젝트

```cmake
add_executable(MyApp main.cpp)

target_include_directories(MyApp PRIVATE
    "path/to/Output/linux/RELEASE/include"
)
target_link_libraries(MyApp PRIVATE
    "path/to/Output/linux/RELEASE/lib/libCoreKit.a"
    # Linux 시스템 라이브러리
    pthread dl rt
)
```

#### Makefile

```makefile
CXXFLAGS += -std=c++17 -I/path/to/Output/linux/RELEASE/include
LDFLAGS  += -L/path/to/Output/linux/RELEASE/lib
LDLIBS   += -lCoreKit -lpthread -ldl -lrt
```

### 주의 사항

- glibc 2.17 이상이 필요합니다 (CentOS 7 호환).
- `libCoreKitC.so` 사용 시 `LD_LIBRARY_PATH` 또는 `rpath` 설정이 필요합니다:
  ```bash
  export LD_LIBRARY_PATH=/path/to/bin:$LD_LIBRARY_PATH
  # 또는 CMake에서:
  set_target_properties(MyApp PROPERTIES
      INSTALL_RPATH "$ORIGIN/../lib"
  )
  ```

---

## Verification (단위 테스트) 빌드

Google Test 기반 테스트 스위트입니다.

```bash
# 빌드 (CoreKit 빌드 후 실행)
cmake -B Build -DCMAKE_BUILD_TYPE=Release
cmake --build Build --target CoreKitVerification --parallel

# 전체 실행
cd Build
ctest --output-on-failure

# 특정 테스트만 실행
ctest -R CircuitBreakerTest
ctest -R MetricsCollectorTest
ctest -R TCPServerFramingTest

# 상세 출력
./Verification/CoreKitVerification --gtest_filter="*" --gtest_output=xml:result.xml
```

### Windows Visual Studio에서 테스트 실행

```bat
cd Build
ctest -C Release --output-on-failure
```

---

## Debug 빌드 사용 시 주의

```cmake
# Debug 빌드 예시
cmake -B Build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON -DCOREKIT_EXPORT_C_ABI=ON
cmake --build Build --config Debug --parallel
```

- Windows: Debug 산출물은 `_D` 후위사를 가집니다 (`CoreKit_D.lib`, `CoreKitC_D.dll`).
- 링크 시 Debug 빌드에서는 반드시 `CoreKit_D.lib`를 지정해야 합니다.
- 디버그 심볼: `CoreKit_Symbols.pdb` (정적 라이브러리용), `CoreKitC_D.pdb` (DLL용).
- `_ITERATOR_DEBUG_LEVEL=0` 은 Debug/Release 모두 적용됩니다 (STL 검사 비활성화 → 성능 보장).
- `/MD` CRT 통일: Debug에도 `/MDd` 대신 `/MD`를 사용하므로, ThirdParty `/MD` 사전빌드와 CRT 불일치가 없습니다.

---

## 빌드 문제 해결

### "Cannot find mbedTLS" 오류

ThirdParty 디렉터리가 올바른 플랫폼 폴더 아래에 있는지 확인합니다.

```
ThirdParty/windows/   ← Windows
ThirdParty/macos_arm/ ← Apple Silicon
ThirdParty/macos_intel/ ← Intel Mac
ThirdParty/linux/     ← Linux
```

### Mbed TLS 헤더와 라이브러리가 서로 다른 빌드에서 온 경우

CoreKit 은 **Mbed TLS 4.1.0** 을 전제로 합니다. 4.x 에서 대칭키·난수·RSA 는 PSA
Crypto API 로 옮겨졌고, 레거시 `mbedtls_aes_*` / `mbedtls_ctr_drbg_*` / `mbedtls_rsa_*`
모듈은 설정으로 끄는 것이 아니라 아예 제거됐습니다.

이 조합이 어긋나면 **빌드와 링크는 통과하지만 실행 중에 힙이 손상됩니다.** 구조체
크기가 헤더와 라이브러리에서 달라지므로 `mbedtls_*_init()` 이 호출부가 확보한 범위
밖을 덮어쓰기 때문입니다. 깨진 지점과 터지는 지점이 멀어서, 엉뚱한 할당에서
죽거나 디버거를 붙이면 재현되지 않는 형태로 나타납니다.

교체한 뒤에는 짝이 맞는지 먼저 확인하세요.

```cpp
#include <mbedtls/x509_crt.h>
#include <mbedtls/pk.h>

static_assert(sizeof(mbedtls_x509_crt)   == 1296, "Mbed TLS 헤더/라이브러리 불일치");
static_assert(sizeof(mbedtls_pk_context) ==  568, "Mbed TLS 헤더/라이브러리 불일치");
```

744 / 16 이 나오면 3.x 구조의 헤더가 섞인 것입니다. 헤더와 라이브러리는 **한 빌드
산출물에서 함께** 가져와 통째로 교체해야 합니다.

재현되지 않는 메모리 오류를 쫓을 때는 AddressSanitizer 빌드가 가장 빠릅니다.

```powershell
cmake -S . -B build_asan -G "Visual Studio 17 2022" -A x64 -DBUILD_TESTING=ON `
  "-DCMAKE_CXX_FLAGS_DEBUG=/MDd /Zi /Ob0 /Od /fsanitize=address" `
  "-DCMAKE_EXE_LINKER_FLAGS=/INCREMENTAL:NO /DEBUG"
cmake --build build_asan --config Debug --parallel
```

실행 시 `clang_rt.asan_dynamic-x86_64.dll` 이 PATH 에 있어야 합니다. MSVC 설치
경로의 `VC\Tools\MSVC\<버전>\bin\Hostx64\x64` 에 들어 있습니다.

### Windows 링크 오류: "unresolved external symbol __imp_..."

시스템 라이브러리가 빠진 경우입니다. 다음을 링커 추가 종속성에 추가합니다:

```
ws2_32.lib pdh.lib psapi.lib dbghelp.lib crypt32.lib
bcrypt.lib normaliz.lib wldap32.lib Iphlpapi.lib Secur32.lib
```

### macOS "library not found for -lcurl"

```bash
# 빌드 시스템이 ThirdParty를 찾지 못하는 경우
cmake -B Build \
      -DCMAKE_PREFIX_PATH="/path/to/CoreKit/ThirdParty/macos_arm" \
      -DCMAKE_BUILD_TYPE=Release
```

### Linux "undefined reference to pthread_create"

```cmake
target_link_libraries(MyApp PRIVATE CoreKit pthread dl rt)
```

### CMake 버전이 낮은 경우

```bash
# Ubuntu에서 최신 CMake 설치
wget https://github.com/Kitware/CMake/releases/download/v3.28.0/cmake-3.28.0-linux-x86_64.sh
chmod +x cmake-3.28.0-linux-x86_64.sh
sudo ./cmake-3.28.0-linux-x86_64.sh --prefix=/usr/local --skip-license
```
