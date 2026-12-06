# CoreKit

[![Headers](https://github.com/HyunJoon-1019/CoreKit/actions/workflows/headers.yml/badge.svg)](https://github.com/HyunJoon-1019/CoreKit/actions/workflows/headers.yml)
[![Docs](https://github.com/HyunJoon-1019/CoreKit/actions/workflows/docs.yml/badge.svg)](https://github.com/HyunJoon-1019/CoreKit/actions/workflows/docs.yml)

> **포트폴리오 공개 저장소** — 공개 API 헤더, 문서, 검증 테스트만 포함합니다.
> 구현부(`src/`)는 공개하지 않으므로 이 저장소만으로는 빌드되지 않습니다.
> 코드 리뷰나 상세 내용이 필요하시면 연락 주세요.

**C++17 크로스플랫폼 산업용 유틸리티 프레임워크**

네트워킹 · 스레딩 · 메트릭 · 크래시 처리처럼 업무용 데스크톱/서버 애플리케이션이 매번 다시 만들게 되는 기반 기능을 한곳에 모았습니다. Windows · macOS · Linux 를 지원하고, C ABI 를 함께 노출해 Python · C# · Go · Rust 에서도 쓸 수 있습니다.

```
공개 헤더   59개   5,253줄
구현부      54개  22,080줄      ← 비공개
검증 테스트 27종   3,194줄      ← 케이스 174개, 전부 통과
```

---

## 모듈

| 모듈 | 내용 |
|---|---|
| **Network** | ACME(Let's Encrypt) · DDNS · mDNS 탐색 · NAT 포트 매핑 · FTP/SFTP · HTTP 서버/클라이언트 · WebSocket · SMTP · IPC · TCP/UDP |
| **Thread** | `ThreadPool` · `Timer` |
| **Memory** | `MemoryPool` · `SlabPool` · `MemoryMonitor` (임계치 콜백) |
| **Utils** | `Result` · `CircuitBreaker` · `Retry` · `RateLimiter` · `EventBus` · `AES256Cipher` · `JsonUtil` |
| **System** | `SysInfo` · `ProcessInfo` · `ProcessManager` · `NetStat` |
| **Time** | `NTP` · `TimeUtil` |
| **Metrics** | `MetricsCollector` |
| **Logging** | `Logger` |
| **Config** | `Config` |
| **Notify** | `TrayIcon` · `ToastNotification` · `NotificationManager` |
| **Crash** | `CrashDump` |
| **Watchdog** | 하트비트 기반 행 감지 |

전체 12개 모듈 중 **Network 가 13,286줄로 가장 큽니다.** 인증서 자동 발급(ACME)부터 공유기 포트 매핑(NAT), 로컬 네트워크 장비 탐색(mDNS)까지 들어 있어, 사내망에 배포하는 서버 애플리케이션이 필요로 하는 네트워크 기능이 대부분 갖춰져 있습니다.

---

## 설계

**`Result<T>` 기반 오류 처리** — 예외를 던지지 않고 성공/실패를 값으로 돌려줍니다. C ABI 경계를 넘길 때 예외가 문제가 되지 않고, 호출부가 실패를 무시할 수 없게 강제합니다.

**`IModule` 공통 수명주기** — 모든 모듈이 같은 초기화/해제 인터페이스를 따릅니다. 애플리케이션 쪽에서 모듈을 균일하게 다룰 수 있습니다.

**C ABI 레이어 (opt-in)** — `-DCOREKIT_EXPORT_C_ABI=ON` 으로 빌드하면 `extern "C"` 심볼을 별도 공유 라이브러리로 내보냅니다. Python ctypes, C# P/Invoke, Go cgo, Rust bindgen 에서 바로 붙습니다.

```cpp
#include <CoreKit/Network/HTTPClient.h>
#include <CoreKit/Utils/CircuitBreaker.h>

// IModule 공통 수명주기 — 모든 모듈이 Init / Shutdown 을 따릅니다
HTTPClient http;
http.Init();

// Result 로 실패를 값으로 다룹니다 (예외를 던지지 않습니다)
auto res = http.Get("https://api.example.com/data");
if (res.IsOK() && res.Value().ok())
    std::cout << res.Value().body;

// 회로 차단기 — 연속 실패가 임계치를 넘으면 요청을 즉시 거부하고,
// resetTimeout 이 지나면 HalfOpen 으로 전환해 한 번 떠봅니다
CircuitBreaker cb;
cb.SetFailureThreshold(3);
cb.SetResetTimeout(30000);
cb.SetOnStateChange([](auto from, auto to) { /* 상태 전이 로깅 */ });
```

공개 API 전문: [`include/CoreKit/`](include/CoreKit/)

---

## 검증

GoogleTest 기반으로 모듈별 테스트를 두었습니다. 네트워크 모듈은 실제로 서버를 띄워 클라이언트와 통신시키는 통합 테스트가 포함됩니다.

| 영역 | 테스트 |
|---|---|
| 네트워크 | `NetworkTest` · `TCPReconnectTest` · `TCPServerFramingTest` · `UDPTest` · `HTTPClientTest` · `WSClientTest` · `WSServerTest` · `FTPTest` · `IPCTest` |
| 메일 | `SMTPClientTest` · `SMTPServerTest` · `MailServerTest` |
| 스레드 · 시간 | `ThreadPoolTest` · `ThreadTest` · `TimeUtilTest` · `NTPWatchdogTest` |
| 메모리 | `MemoryPoolTest` · `MemoryMonitorTest` |
| 유틸 | `ResultTest` · `CircuitBreakerTest` · `AES256Test` · `JsonUtilTest` · `StringUtilTest` |
| 시스템 | `SystemTest` · `SystemMonitorTest` · `ProcessManagerTest` · `NetStatTest` · `CrashDumpTest` |
| 설정 · 메트릭 | `ConfigLoggerTest` · `MetricsCollectorTest` |

현재 상태는 **33개 스위트 174개 케이스 전부 통과**입니다. 외부 네트워크에 의존하는 5개(httpbin 왕복, 존재하지 않는 호스트 접속)는 결과가 환경에 좌우되므로 기본 비활성입니다.

```
[==========] 174 tests from 33 test suites ran. (9700 ms total)
[  PASSED  ] 174 tests.
```

Debug 빌드는 AddressSanitizer(`/fsanitize=address`) 를 켠 상태로도 같은 174개가 통과하며, 보고되는 메모리 오류는 없습니다. 재현되지 않는 힙 손상을 쫓을 때 유용했던 설정은 [Build Guide](docs/Build_Guide.md#빌드-문제-해결) 에 적어 두었습니다.

테스트 소스: [`verification/`](verification/)

---

## 문서

| 문서 | 내용 |
|---|---|
| [User_Guide.md](docs/User_Guide.md) | 모듈별 사용법 (42KB) |
| [Library.md](docs/Library.md) | 라이브러리 구조와 의존성 |
| [Build_Guide.md](docs/Build_Guide.md) | 플랫폼별 빌드 |

---

## 빌드

| 플랫폼 | 컴파일러 |
|---|---|
| Windows 10/11 x64 | MSVC 2022 |
| macOS (Apple Silicon / Intel) | Clang |
| Linux x64 | GCC 11+ |

```bash
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release

# 테스트까지 빌드
cmake -S . -B build -DBUILD_TESTING=ON

# C ABI 공유 라이브러리까지
cmake -S . -B build -DCOREKIT_EXPORT_C_ABI=ON
```

mbedTLS 등 프리빌드 의존성은 용량 때문에 저장소에 포함하지 않았습니다. JSON 처리는 [nlohmann/json](https://github.com/nlohmann/json) (MIT) 을 사용합니다.

## 라이선스

[LICENSE](LICENSE) 를 참고하세요 — 열람과 기술 검토는 허용하되, 사용 권한은 부여하지 않습니다.
