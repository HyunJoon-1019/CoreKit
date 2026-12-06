# CoreKit ??Library Overview

## 媛쒖슂

CoreKit? C++17 湲곕컲??硫?고뵆?ロ뤌 ?곗뾽???좏떥由ы떚 ?쇱씠釉뚮윭由ъ엯?덈떎.  
?ㅽ듃?뚰궧쨌濡쒓퉭쨌?ㅼ젙쨌硫붾え由?룹떆?ㅽ뀥 紐⑤땲?곕쭅쨌硫뷀듃由?룸났?먰깂?μ꽦 ?⑦꽩???⑥씪 ?명꽣?섏씠?ㅻ줈 ?쒓났?섎ŉ, Windows / macOS / Linux?먯꽌 ?숈씪??API濡??숈옉?⑸땲??

---

## ?ㅺ퀎 ?먯튃

| ?먯튃 | ?ㅻ챸 |
|------|------|
| **?덉쇅 ?놁쓬** | 紐⑤뱺 ?ㅻ쪟瑜?`Result<T>` 濡??쒗쁽?⑸땲?? ?덉쇅媛 ?쇱씠釉뚮윭由?寃쎄퀎瑜??섏? ?딆뒿?덈떎. |
| **Pimpl ?⑦꽩** | 紐⑤뱺 紐⑤뱢??`struct Impl` 濡?援ы쁽 ?몃??ы빆??罹≪뒓?뷀빀?덈떎. ?ㅻ뜑 蹂寃??놁씠 援ы쁽??援먯껜?????덉뒿?덈떎. |
| **?섏〈??理쒖냼??* | mbedTLS 쨌 nlohmann/json 쨌 libcurl ??媛吏 ?몃? ?쇱씠釉뚮윭由щ쭔 ?ъ슜?⑸땲?? |
| **?ㅻ젅???덉쟾** | 紐⑤뱺 怨듦컻 API??硫?곗뒪?덈뱶 ?섍꼍?먯꽌 ?덉쟾?⑸땲?? |
| **C-ABI 吏??* | `CoreKitC` 怨듭쑀 ?쇱씠釉뚮윭由щ줈 Python / C# / Go / Rust 諛붿씤?⑹쓣 吏?먰빀?덈떎. |

---

## ?쇱씠釉뚮윭由?援ъ“

```
CoreKit/
?쒋?? CMakeLists.txt                  # 硫붿씤 鍮뚮뱶 ?뚯씪
?쒋?? build.bat / build.sh            # OS蹂?鍮뚮뱶 ?ㅽ겕由쏀듃
?쒋?? CoreKit/
??  ?쒋?? include/CoreKit/            # 怨듦컻 ?ㅻ뜑 (諛고룷 ???
??  ??  ?쒋?? CoreKit.h               # ?깃???吏꾩엯????  ??  ?쒋?? CoreKitTypes.h          # 怨듭슜 ??끒룹뿴嫄고삎쨌肄쒕갚
??  ??  ?쒋?? CoreKitC.h              # C-ABI ?명꽣?섏씠????  ??  ?쒋?? IModule.h               # 紐⑤뱢 湲곕컲 ?대옒????  ??  ?쒋?? Config/                 # ?ㅼ젙 愿由???  ??  ?쒋?? Crash/                  # ?щ옒???ㅽ봽
??  ??  ?쒋?? Logging/                # 濡쒓퉭
??  ??  ?쒋?? Memory/                 # 硫붾え由??
??  ??  ?쒋?? Metrics/                # 硫뷀듃由??섏쭛
??  ??  ?쒋?? Network/                # ?ㅽ듃?뚰겕 (TCP쨌UDP쨌HTTP쨌WS쨌IPC쨌FTP)
??  ??  ?쒋?? System/                 # ?쒖뒪???뺣낫
??  ??  ?쒋?? Thread/                 # ?ㅻ젅???쨌??대㉧
??  ??  ?쒋?? Time/                   # ?쒓컙 ?좏떥쨌NTP
??  ??  ?쒋?? Utils/                  # 怨듭슜 ?좏떥 (Result쨌AES쨌JSON쨌CB쨌Rate쨌Retry쨌EventBus)
??  ??  ?붴?? Watchdog/               # ?ㅻ젅??媛먯떆
??  ?붴?? src/                        # 援ы쁽 (.cpp)
?쒋?? ThirdParty/                     # ?뚮옯?쇰퀎 ?ъ쟾 鍮뚮뱶 ?섏〈????  ?쒋?? windows/
??  ?쒋?? macos_arm/
??  ?쒋?? macos_intel/
??  ?붴?? linux/
?쒋?? Verification/                   # Google Test ?뚯뒪???ㅼ쐞???쒋?? Output/                         # 鍮뚮뱶 寃곌낵臾??붴?? Doc/                            # 臾몄꽌
```

---

## 紐⑤뱢 紐⑸줉

### ?듭떖 ?명봽??
| 紐⑤뱢 | ?ㅻ뜑 | ?ㅻ챸 |
|------|------|------|
| **CoreKit** (?깃??? | `CoreKit.h` | 紐⑤뱢 ?깅줉쨌珥덇린?붋룹쓽議댁꽦 ?닿껐쨌?고???ON/OFF |
| **IModule** | `IModule.h` | 紐⑤뱺 紐⑤뱢??湲곕컲 ?대옒??(`Init` / `Shutdown`) |
| **Result\<T\>** | `Utils/Result.h` | ?덉쇅 ?녿뒗 ?먮윭 泥섎━. `IsOK()` / `IsError()` / `Code()` / `Error()` |
| **ErrorCode** | `CoreKitTypes.h` | 17媛?援ъ“?붾맂 ?먮윭 肄붾뱶 ?닿굅??|

### ?ㅼ젙 쨌 濡쒓퉭

| 紐⑤뱢 | ?ㅻ뜑 | 二쇱슂 湲곕뒫 |
|------|------|-----------|
| **Config** | `Config/Config.h` | INI쨌JSON ?뚯씪 ?뚯떛, AES-256 ?뷀샇???꾨뱶, ?뚯씪 媛먯떆(?ル━濡쒕뱶), 蹂寃?肄쒕갚 |
| **Logger** | `Logging/Logger.h` | ?덈꺼 ?꾪꽣(Debug/Info/Warn/Error), ?뚯씪 異쒕젰+濡ㅻ쭅, ???쒕∼ ?뺤콉, Text/JSON ?щ㎎, 怨좎젙 ?꾨뱶 |

### ?ㅽ듃?뚰겕

| 紐⑤뱢 | ?ㅻ뜑 | 二쇱슂 湲곕뒫 |
|------|------|-----------|
| **TCPServer** | `Network/TCP/TCPServer.h` | IOCP(Win)/kqueue(mac)/epoll(Linux) 鍮꾨룞湲? TLS, ?꾨젅?대컢(Raw/LP/LD), ?몄뀡 愿由?|
| **TCPClient** | `Network/TCP/TCPClient.h` | Sync/Async, TLS, ?먮룞 ?ъ뿰寃?吏??諛깆삤??, ?꾨젅?대컢 |
| **UDPServer** | `Network/UDP/UDPServer.h` | Sync/Async, DTLS, 硫?곗틦?ㅽ듃 洹몃９ 媛???덊눜 |
| **UDPClient** | `Network/UDP/UDPClient.h` | 釉뚮줈?쒖틦?ㅽ듃, 硫?곗틦?ㅽ듃, TTL쨌?명꽣?섏씠???ㅼ젙 |
| **HTTPClient** | `Network/HTTPClient.h` | GET/POST/PUT/DELETE/PATCH, 鍮꾨룞湲?肄쒕갚, `std::future` API, Keep-Alive |
| **WSClient** | `Network/WSClient.h` | RFC 6455, ws://쨌wss://(TLS), ?먮룞 ?ъ뿰寃? Ping/Pong ?먮룞 泥섎━ |
| **IPCServer** | `Network/IPC/IPCServer.h` | Named Pipe(Win) / Unix Domain Socket(POSIX), 4諛붿씠??LE 湲몄씠 ?꾨━?쎌뒪 |
| **IPCClient** | `Network/IPC/IPCClient.h` | IPC ?대씪?댁뼵?? ?숆린 Send쨌Recv |
| **FTPClient** | `Network/FTPClient.h` | FTP Passive 紐⑤뱶, Upload/Download/List, 鍮꾨룞湲?|
| **SFTPClient** | `Network/SFTPClient.h` | SFTP(SSH), 鍮꾨?踰덊샇쨌???몄쬆, Upload/Download/List |
| **SMTPClient** | `Network/Mail/SMTPClient.h` | SMTP 메일 발송, EHLO/AUTH LOGIN, STARTTLS, 동기/비동기 Send |
| **SMTPServer** | `Network/Mail/SMTPServer.h` | SMTP 메일 수신, 상태 머신, .eml 파일 저장, 수신 콜백 |
| **POP3Server** | `Network/Mail/POP3Server.h` | POP3 메일 제공(RFC 1939), USER/PASS/STAT/LIST/RETR/DELE/QUIT/UIDL/TOP/RSET/NOOP/CAPA |
| **IMAPServer** | `Network/Mail/IMAPServer.h` | IMAP4rev1 메일 제공(RFC 3501), LOGIN/SELECT/FETCH/STORE/SEARCH/EXPUNGE/CREATE/DELETE/RENAME/COPY/LIST/LSUB/STATUS/CLOSE/NOOP/CAPABILITY/LOGOUT |
| **MailReader** | `Network/Mail/MailReader.h` | 프로토콜 자동 감지(POP3/IMAP) 읽기 클라이언트, 통합 API(Login/List/Fetch/Delete/Search) |
| **MailMessage** | `Network/Mail/MailMessage.h` | RFC 2822 메일 데이터 구조체, 생성/파싱, UTF-8 Subject 인코딩(RFC 2047) |

### 硫붾え由?愿由?
| 紐⑤뱢 | ?ㅻ뜑 | 二쇱슂 湲곕뒫 |
|------|------|-----------|
| **MemoryPool** | `Memory/MemoryPool.h` | 怨좎젙 ?ш린 踰꾪띁 ?, Zero-copy RAII, ?먮룞 諛섎궔, `Trim()` ?섎룞 RSS 諛곗삩 媛??|
| **SlabPool** | `Memory/SlabPool.h` | ?ㅼ쨷 ?ш린 踰꾪궥(O(log N) ?좊떦), ?ㅻ젅???덉쟾 |
| **MemoryMonitor** | `Memory/MemoryMonitor.h` | Working Set쨌Virtual Memory 異붿쟻, ?꾧퀎媛?寃쎄퀬 肄쒕갚 |

### ?ㅻ젅??쨌 ??대㉧

| 紐⑤뱢 | ?ㅻ뜑 | 二쇱슂 湲곕뒫 |
|------|------|-----------|
| **ThreadPool** | `Thread/ThreadPool.h` | ?묒뾽 ?? `Post()` / `Submit<F>()`(`std::future` 諛섑솚), CPU 肄붿뼱 ??湲곕낯媛?|
| **Timer** | `Thread/Timer.h` | 諛섎났(`Schedule`) / ?쇳쉶??`ScheduleOnce`), `Cancel` / `CancelAll` |

### ?쒓컙 쨌 ?쒖뒪??
| 紐⑤뱢 | ?ㅻ뜑 | 二쇱슂 湲곕뒫 |
|------|------|-----------|
| **TimeUtil** | `Time/TimeUtil.h` | ?щ㎎ 臾몄옄???앹꽦, 諛由ъ큹쨌留덉씠?щ줈珥? ??꾩뒪?ы봽 蹂??|
| **NTP** | `Time/NTP.h` | RFC 5905 4-??꾩뒪?ы봽 ?ㅽ봽??怨꾩궛, KoD(?덉씠??諛깆삤??嫄곕?) ?뚯떥, `condition_variable` 湲곕컲 二쇨린 ?湲?|
| **SysInfo** | `System/SysInfo.h` | OS 踰꾩쟾쨌CPU ?대쫫쨌肄붿뼱 ?샕룸Ъ由?硫붾え由?|
| **ProcessInfo** | `System/ProcessInfo.h` | ?꾩옱 ?꾨줈?몄뒪 硫붾え由?텰PU쨌?낇????ㅻ깄??|
| **ProcessManager** | `System/ProcessManager.h` | ?꾨줈?몄뒪 ?닿굅쨌醫낅즺쨌?쇱떆以묒?쨌?곗꽑?쒖쐞 ?ㅼ젙 |
| **NetStat** | `System/NetStat.h` | ?쒖꽦 TCP/UDP ?곌껐 紐⑸줉 |

### 硫뷀듃由?쨌 愿痢?
| 紐⑤뱢 | ?ㅻ뜑 | 二쇱슂 湲곕뒫 |
|------|------|-----------|
| **MetricsCollector** | `Metrics/MetricsCollector.h` | Counter쨌Gauge쨌Histogram쨌Summary, Prometheus ?띿뒪???щ㎎, HTTP ?쒕쾭(`/metrics`쨌`/health`) |

### 蹂듭썝?꾨젰???⑦꽩

| 紐⑤뱢 | ?ㅻ뜑 | 二쇱슂 湲곕뒫 |
|------|------|-----------|
| **CircuitBreaker** | `Utils/CircuitBreaker.h` | Closed/Open/HalfOpen ?곹깭 癒몄떊, `Call<R>(fn)` ?섑븨 |
| **RateLimiter** | `Utils/RateLimiter.h` | ?좏겙 踰꾪궥, `TryAcquire()` (鍮꾩감?? / `Acquire()` (李⑤떒+??꾩븘?? |
| **Retry** | `Utils/Retry.h` | 吏??諛깆삤?? 吏?? `Execute<R>(fn)` ?섑븨 |

### ?좏떥由ы떚

| 紐⑤뱢 | ?ㅻ뜑 | 二쇱슂 湲곕뒫 |
|------|------|-----------|
| **EventBus** | `Utils/EventBus.h` | ????덉쟾 Pub-Sub, `Subscribe<T>` / `Publish<T>` / `Unsubscribe<T>` |
| **AES256Cipher** | `Utils/AES256Cipher.h` | AES-256-CBC, AutoIV, PKCS#7 패딩, Mbed TLS PSA Crypto 기반 |
| **JsonUtil** | `Utils/JsonUtil.h` | JSON ?뚯떛쨌吏곷젹?? 以묒꺽 寃쎈줈 ?묎렐(`GetNestedString`), ?먮윭 硫붿떆吏 異붿텧 |
| **StringUtil** | `Utils/StringUtil.h` | UTF-8?봚ide 蹂?? Split쨌Trim쨌ToLower쨌ToUpper |

### ?덉젙??
| 紐⑤뱢 | ?ㅻ뜑 | 二쇱슂 湲곕뒫 |
|------|------|-----------|
| **Watchdog** | `Watchdog/Watchdog.h` | ?ㅻ젅???묐떟??媛먯떆, `Heartbeat()` ?몄텧 ?꾨씫 ??肄쒕갚 諛쒗솕, `condition_variable` 湲곕컲 ?뺣? 紐⑤땲?곕쭅 (busy-wait ?놁쓬) |
| **CrashDump** | `Crash/CrashDump.h` | Windows SEH minidump / POSIX ?쒓렇???몃뱾?? ?щ옒???ㅽ봽 ?뚯씪 ?앹꽦 |

---

## ?몃? ?섏〈??
| ?쇱씠釉뚮윭由?| 踰꾩쟾 | ?⑸룄 |
|-----------|------|------|
| **Mbed TLS** | 4.1.0 | TLS · DTLS · AES-256 · SHA-1 · SHA-256 · Base64 · CSPRNG (PSA Crypto API) |
| **libcurl** | 8.x | HTTP(S)쨌FTP쨌SFTP (?뺤쟻 留곹겕) |
| **libssh2** | 1.x | SFTP SSH ?꾩넚 怨꾩링 |
| **nlohmann/json** | 3.x | JSON ?뚯떛쨌吏곷젹??(?ㅻ뜑 ?꾩슜) |
| **zlib** | 1.x | ?뺤텞 (libcurl ?섏〈) |
| **Google Test** | 1.14 | ?⑥쐞 ?뚯뒪??(Verification ?꾩슜) |

---

## ????쒖뒪??
### Result\<T\>

```cpp
// ?깃났 寃쎈줈
Result<int> r = someFunc();
if (r.IsOK()) {
    int value = r.Value();
}

// ?ㅽ뙣 寃쎈줈
if (r.IsError()) {
    std::string msg  = r.Error();
    auto code = static_cast<ErrorCode>(r.Code());
}

// 肄붾뱶 + 硫붿떆吏 ?앹꽦
return Result<void>(ErrorCode::ConnectionTimeout, "Connection timed out after 5s");
```

### ErrorCode ?꾩껜 紐⑸줉

```cpp
enum class ErrorCode : int {
    None, Unknown, NotInitialized, AlreadyInitialized,
    InvalidArgument, NotFound, ParseError, IoError, PermissionDenied,
    ConnectionRefused, ConnectionTimeout, ConnectionLost,
    TLSHandshakeFailed, DNSResolutionFailed,
    CircuitOpen, RateLimited, MaxRetriesExceeded
};
```

### FramingMode

TCP ?섏떊 ?곗씠??議곕┰ ?꾨왂?낅땲??

| 媛?| ?ㅻ챸 |
|----|------|
| `Raw` | ?꾨젅?대컢 ?놁쓬. ?섏떊 利됱떆 肄쒕갚 (湲곕낯媛? |
| `LengthPrefix` | ??4諛붿씠??LE uint32)媛 ?섏씠濡쒕뱶 湲몄씠. ?꾩쟾??硫붿떆吏 ?⑥쐞濡?肄쒕갚 |
| `LineDelimited` | `\n` (?먮뒗 `\r\n`) 援щ텇?? ??以꾩뵫 肄쒕갚. `\r` ?먮룞 ?쒓굅 |

---

## C-ABI ?명꽣?섏씠??
`CoreKitC` 怨듭쑀 ?쇱씠釉뚮윭由щ뒗 ?꾩껜 湲곕뒫??C ?щ낵濡??몄텧?⑸땲??

```c
// ?먮윭 泥섎━
const char* CK_GetLastError();

// ?쇱씠釉뚮윭由?珥덇린??CK_Library_RegisterBuiltins();
CK_Library_Init("Logger,Config");
CK_Library_Shutdown();

// 紐⑤뱢 ?ъ슜 ?덉떆 (Logger)
void* logger = CK_Logger_Create();
CK_Logger_Info(logger, "Hello from C");
CK_Logger_Destroy(logger);
```

Python ?덉떆:
```python
import ctypes
lib = ctypes.CDLL("CoreKitC.dll")
lib.CK_Library_RegisterBuiltins()
lib.CK_Library_Init(b"Logger")
logger = lib.CK_Logger_Create()
lib.CK_Logger_Info(logger, b"Hello from Python")
lib.CK_Logger_Destroy(logger)
lib.CK_Library_Shutdown()
```

---

## 鍮뚮뱶 寃곌낵臾?
```
Output/
?쒋?? windows/
??  ?쒋?? DEBUG/
??  ??  ?쒋?? lib/CoreKit_D.lib        # ?뺤쟻 ?쇱씠釉뚮윭由?(_D suffix)
??  ??  ?쒋?? lib/CoreKit_Symbols.pdb  # ?곸꽭 ?붾쾭洹??щ낵
??  ??  ?쒋?? bin/CoreKitC_D.dll       # C-ABI DLL (-DCOREKIT_EXPORT_C_ABI=ON ??
??  ??  ?쒋?? bin/CoreKitC_D.pdb       # C-ABI DLL ?붾쾭洹??щ낵
??  ??  ?붴?? include/CoreKit/         # 諛고룷???ㅻ뜑
??  ?붴?? RELEASE/
??      ?쒋?? lib/CoreKit.lib          # ?뺤쟻 ?쇱씠釉뚮윭由?(理쒖쟻??
??      ?쒋?? bin/CoreKitC.dll         # C-ABI DLL (-DCOREKIT_EXPORT_C_ABI=ON ??
??      ?붴?? include/CoreKit/
?쒋?? macos/
??  ?붴?? RELEASE/
??      ?쒋?? lib/libCoreKit.a
??      ?붴?? include/CoreKit/
?붴?? linux/
    ?붴?? RELEASE/
        ?쒋?? lib/libCoreKit.a
        ?붴?? include/CoreKit/
```
