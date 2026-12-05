# CoreKit Test System Overview (테스트 시스템 개요)

이 문서는 CoreKit C++ 프레임워크의 테스트 코어인 `CoreKitVerification` 시스템 구조와, Google Test 프레임워크가 프로젝트 내에서 어떻게 구동되고 활용되는지 설명합니다.

---

## 1. 테스트 실행 구조

현재 CoreKit의 검증 코어(Verification)는 Google Test(GTest) v1.14.0 프레임워크를 기반으로 작성되어 있으며, Windows 환경에서는 MSVC 컴파일러 기반의 C++17 표준으로 구동됩니다.

- **빌드 파이프라인:** CMake `FetchContent`를 통해 GTest v1.14.0 소스를 직접 빌드합니다. `/MD` (MultiThreaded DLL) CRT를 `gtest_force_shared_crt=ON`으로 강제하여 CoreKit과 동일한 CRT를 사용함으로써 `LNK2038` 충돌을 원천 차단합니다.
- **테스트 격리(Isolation):** 각 모듈 및 스레드 자원은 `.cpp` 단위의 `TEST` 함수에서 완전히 격리됩니다. 인스턴스를 하나 띄우더라도 포트 스위칭(Port Allocation) 등이 고유하게 동작하여 다른 테스트와 충돌하지 않습니다.
- **테스트 결과 (Reports):** 터미널 Console 출력을 기본으로 하지만, CI 파이프라인 연계를 위해 빌드 직후 `--gtest_output` 인자를 사용하여 `Verification_Result` 루트 폴더 내에 `XML` 및 `TXT` 두 가지 포맷으로 결과를 실시간 익스포트하도록 설계되었습니다.
- **C-ABI 검증:** `-DCOREKIT_EXPORT_C_ABI=ON` 빌드 시, `test_corekit_c_api.py` Python 스크립트를 POST_BUILD 훅으로 자동 실행하여 31개 C-ABI 항목을 추가 검증합니다.

---

## 2. Google Test (GTest) 프레임워크 설명

[Google Test](https://github.com/google/googletest)는 C++를 위한 강력한 단위 테스트 프레임워크로, `TEST()` 매크로나 `TEST_F()` 기반의 픽스처(Fixture) 매크로를 사용하여 복잡한 애플리케이션의 유효성을 검증합니다.

### 주요 검증 함수 (Assertions)

| 매크로 | 수준 | 설명 |
|--------|------|------|
| `EXPECT_TRUE(cond)` | Non-fatal | 조건 참 검증. 실패해도 이후 테스트 계속 수집 |
| `EXPECT_FALSE(cond)` | Non-fatal | 조건 거짓 검증 |
| `EXPECT_EQ(a, b)` | Non-fatal | 두 값 일치 비교 (문자열은 `EXPECT_STREQ` 권장) |
| `ASSERT_TRUE(cond)` | **Fatal** | 실패 시 해당 테스트 함수를 즉시 **강제 종료** |
| `EXPECT_NEAR(a, b, eps)` | Non-fatal | 부동소수점 근사값 비교 |

---

## 3. 프레임워크 커버리지 (결과 요약)

현재 CoreKit 시스템은 다음 14개 도메인을 테스트합니다. 빌드 결과 **경고 0, 오류 0** 기준으로 통과됩니다.

| 테스트 파일 | 도메인 | 주요 검증 항목 |
|------------|--------|--------------|
| `ResultTest.cpp` | Utils | `Result<T>` 성공·실패·코드·ValueOr |
| `TimeUtilTest.cpp` | Time | 포맷 문자열, EpochMs, MonotonicMs |
| `StringUtilTest.cpp` | Utils | Split·Trim·UTF-8 변환 |
| `JsonUtilTest.cpp` | Utils | Parse·Stringify·GetNested |
| `ThreadPoolTest.cpp` | Thread | Post·Submit·과부하 Stress |
| `ThreadTest.cpp` | Thread | Timer Schedule/ScheduleOnce/Cancel |
| `SystemTest.cpp` | System | SysInfo·ProcessInfo 스냅샷 |
| `SystemMonitorTest.cpp` | System | MemoryMonitor Working Set 추적 |
| `ProcessManagerTest.cpp` | System | 프로세스 열거·우선순위 |
| `NetworkTest.cpp` | Network | TCP/UDP Client-Server 연결·TLS Negative Test |
| `TCPServerFramingTest.cpp` | Network | LengthPrefix·LineDelimited 프레이밍 |
| `TCPReconnectTest.cpp` | Network | 자동 재연결 로직 |
| `UDPTest.cpp` | Network | 브로드캐스트·멀티캐스트 |
| `WSClientTest.cpp` / `WSServerTest.cpp` | Network | WebSocket RFC 6455 |
| `FTPTest.cpp` | Network | FTP Passive 업로드·다운로드 |
| `IPCTest.cpp` | Network | Named Pipe (Win) / Unix Socket |
| `HTTPClientTest.cpp` | Network | GET/POST/비동기 |
| `MemoryPoolTest.cpp` | Memory | Acquire·반납·Trim·SlabPool |
| `AES256Test.cpp` | Crypto | AutoIV 암·복호화 체이닝 |
| `CircuitBreakerTest.cpp` | Resilience | Closed→Open→HalfOpen 상태 전이 |
| `MetricsCollectorTest.cpp` | Metrics | Counter·Gauge·Histogram·Summary·HTTP |
| `ConfigLoggerTest.cpp` | Config/Log | INI 파싱·암호화·파일 롤링·큐 드롭 |
| `NTPWatchdogTest.cpp` | Time/Watch | NTP 오프셋·KoD 처리, Watchdog Heartbeat |

---

## 4. 구동 방식 (How to run)

자동 빌드 스크립트(`build.bat`)가 빌드 후 자동으로 `CoreKitVerification.exe`를 실행하고 `Verification_Result/` 폴더에 결과를 저장합니다.

### 수동 실행

```powershell
# Debug 빌드 결과 실행
.\Build\windows\Verification\Debug\CoreKitVerification.exe

# 결과 리포트 출력 (XML + TXT)
.\Build\windows\Verification\Debug\CoreKitVerification.exe `
    --gtest_output=xml:Verification_Result\Verification_Result_Debug.xml `
    > Verification_Result\Verification_Result_Debug.txt

# 특정 모듈만 테스트 (필터링)
.\Build\windows\Verification\Debug\CoreKitVerification.exe --gtest_filter=NetworkTest.*
.\Build\windows\Verification\Debug\CoreKitVerification.exe --gtest_filter=MemoryPool*
.\Build\windows\Verification\Debug\CoreKitVerification.exe --gtest_filter=*Watchdog*

# ctest를 통한 실행
cd Build\windows
ctest -C Debug --output-on-failure
ctest -C Release -R TCPServerFramingTest
```

### C-ABI Python 테스트 (별도 실행 시)

```powershell
python Verification\test_corekit_c_api.py `
    Output\windows\DEBUG\bin\CoreKitC_D.dll
```

---

## 5. 최근 개선 사항 (v2026.04)

| 항목 | 내용 |
|------|------|
| **스레드 안전성** | `CoreKit::IsEnabled()`·`GetState()`·`GetAllStates()`에 `modulesMutex` 추가 |
| **NTP Shutdown 응답성** | `SyncThread` 500ms 폴링 → `condition_variable.wait_for` (즉시 종료) |
| **Logger 크로스 플랫폼** | `RollFile` 경로 분리를 `rfind('/')` → `std::filesystem::path` |
| **TCPClient 코드 정리** | `sharedAutoReconnect` dead code 3줄 제거 |
| **CMakeLists Unix 링크** | 중복 `target_link_libraries` 블록 제거 |
