# CoreKit ??User Guide

## 紐⑹감

1. [?쇱씠釉뚮윭由?珥덇린??諛??뺣━](#1-?쇱씠釉뚮윭由?珥덇린??諛??뺣━)
2. [Result\<T\> ???먮윭 泥섎━](#2-resultt--?먮윭-泥섎━)
3. [Logger ??濡쒓퉭](#3-logger--濡쒓퉭)
4. [Config ???ㅼ젙 愿由?(#4-config--?ㅼ젙-愿由?
5. [TCPServer / TCPClient ??TCP ?듭떊](#5-tcpserver--tcpclient--tcp-?듭떊)
6. [UDPServer / UDPClient ??UDP ?듭떊](#6-udpserver--udpclient--udp-?듭떊)
7. [HTTPClient ??HTTP(S) ?붿껌](#7-httpclient--https-?붿껌)
8. [WSClient ??WebSocket](#8-wsclient--websocket)
9. [IPCServer / IPCClient ???꾨줈?몄뒪 媛??듭떊](#9-ipcserver--ipcclient--?꾨줈?몄뒪-媛??듭떊)
10. [FTPClient / SFTPClient ???뚯씪 ?꾩넚](#10-ftpclient--sftpclient--?뚯씪-?꾩넚)
11. [MetricsCollector ??硫뷀듃由?(#11-metricscollector--硫뷀듃由?
12. [CircuitBreaker ???쒗궥 釉뚮젅?댁빱](#12-circuitbreaker--?쒗궥-釉뚮젅?댁빱)
13. [RateLimiter ???띾룄 ?쒗븳](#13-ratelimiter--?띾룄-?쒗븳)
14. [Retry ???ъ떆??(#14-retry--?ъ떆??
15. [EventBus ???대깽??踰꾩뒪](#15-eventbus--?대깽??踰꾩뒪)
16. [ThreadPool / Timer ???ㅻ젅??(#16-threadpool--timer--?ㅻ젅??
17. [MemoryPool / SlabPool ??硫붾え由??](#17-memorypool--slabpool--硫붾え由??)
18. [AES256Cipher ???뷀샇??(#18-aes256cipher--?뷀샇??
19. [JsonUtil ??JSON ?좏떥](#19-jsonutil--json-?좏떥)
20. [?쒖뒪??紐⑤뱢 (SysInfo / ProcessManager / Watchdog)](#20-?쒖뒪??紐⑤뱢)
21. [C-ABI ?명꽣?섏씠??(#21-c-abi-?명꽣?섏씠??
22. [Mail 모듈 (SMTP/POP3/IMAP)](#22-mail-모듈)

---

## 1. ?쇱씠釉뚮윭由?珥덇린??諛??뺣━

CoreKit? ?깃????⑺넗由?`CoreKit::Instance()`)瑜??듯빐 紐⑤뱢 ?섎챸二쇨린瑜?愿由ы빀?덈떎.  
?ъ슜 ?꾩뿉 諛섎뱶???댁옣 紐⑤뱢???깅줉?섍퀬 ?꾩슂??紐⑤뱢??珥덇린?뷀빐???⑸땲??

```cpp
#include "CoreKit/CoreKit.h"
using namespace CoreKit;

int main()
{
    // ?? C++ API: 紐⑤뱢 吏곸젒 ?몄뒪?댁뒪??(沅뚯옣) ?????????????????????????
    Logger logger;
    logger.Init();
    logger.Info("CoreKit initialized");
    logger.Shutdown();

    // ?? ?⑺넗由?湲곕컲: ?섏〈???먮룞 ?닿껐???꾩슂??寃쎌슦 ?????????????????
    // ?ъ슜??紐⑤뱢 ?⑺넗由щ? 癒쇱? ?깅줉?⑸땲??
    auto& ck = CoreKit::Instance();
    CoreKit::RegisterModule("Logger", [] { return std::make_unique<Logger>(); });
    CoreKit::RegisterModule("Config", [] { return std::make_unique<Config>(); });

    // ?꾩슂??紐⑤뱢留?珥덇린??(?섏〈???먮룞 ?닿껐)
    ck.Init({ "Logger", "Config" });

    // 紐⑤뱢 ?묎렐
    auto* lg = ck.Get<Logger>();
    if (lg) lg->Info("Factory-based init complete");

    // ?뺣━ (?뚮㈇?먯뿉?쒕룄 ?먮룞 ?몄텧??
    ck.Shutdown();
    return 0;
}
```

### ?고???紐⑤뱢 ?쒖뼱

```cpp
// ?뱀젙 紐⑤뱢留?耳쒓린/?꾧린
ck.Enable("MetricsCollector");
ck.Disable("Watchdog");

// 紐⑤뱢 ?곹깭 ?뺤씤 (?ㅻ젅???덉쟾: ?대??곸쑝濡?modulesMutex 蹂댄샇)
bool active = ck.IsEnabled("Logger");
ModuleState state = ck.GetState("Config");
// state.status: Active / AutoEnabled / Inactive / Failed

// ?꾩껜 紐⑤뱢 ?곹깭 議고쉶
for (const auto& s : ck.GetAllStates())
    std::cout << s.module << ": " << (int)s.status << "\n";
```

### ?ㅼ쨷 ?몄뒪?댁뒪 ?앹꽦 (?뚯폆 ?대옒??

TCPClient, TCPServer, UDPClient ?깆? ?щ윭 ?몄뒪?댁뒪媛 ?꾩슂??寃쎌슦 `Create<T>()`瑜??ъ슜?⑸땲??  
CoreKit???섎챸二쇨린瑜?愿由ы븯硫?`Shutdown()` ???먮룞 ?뺣━?⑸땲??

```cpp
auto client1 = ck.Create<TCPClient>();
auto client2 = ck.Create<TCPClient>();
// client1, client2 ??std::shared_ptr<TCPClient>
```

---

## 2. Result\<T\> ???먮윭 泥섎━

紐⑤뱺 API???덉쇅 ???`Result<T>` 瑜?諛섑솚?⑸땲??

```cpp
#include "CoreKit/Utils/Result.h"
#include "CoreKit/CoreKitTypes.h"  // ErrorCode
using namespace CoreKit;

// ?깃났 ?뺤씤
auto r = client.Connect("127.0.0.1", 8080);
if (!r.IsOK()) {
    // 臾몄옄??硫붿떆吏
    std::string msg = r.Error();

    // 援ъ“?붾맂 ?먮윭 肄붾뱶
    auto code = static_cast<ErrorCode>(r.Code());
    if (code == ErrorCode::ConnectionTimeout)
        logger->Warn("Connect timed out, retrying...");
}

// 媛?諛섑솚 ???auto result = JsonUtil::GetString(json, "name");
if (result.IsOK()) {
    std::string name = result.Value();
}
std::string name = result.ValueOr("unknown");  // ?ㅽ뙣 ??湲곕낯媛?
// 吏곸젒 ?앹꽦
Result<int> ok(42);
Result<int> fail("Something went wrong");
Result<int> coded(ErrorCode::NotFound, "Key 'user_id' not found");
Result<void> voidOk = Result<void>::Success();
```

---

## 3. Logger ??濡쒓퉭

```cpp
#include "CoreKit/Logging/Logger.h"
using namespace CoreKit;

Logger logger;
logger.Init();

// 湲곕낯 ?ㅼ젙
logger.SetMinLevel(LogLevel::Info);            // Debug ?댄븯 臾댁떆
logger.SetLogPath("logs/app.log");             // ?뚯씪 異쒕젰
logger.SetMaxFileSize(10 * 1024 * 1024);       // 10MB 濡ㅻ쭅
logger.SetMaxFiles(5);                         // 理쒕? 5媛??뚯씪 ?좎?

// ???뺤콉
logger.SetQueueCapacity(10000);                // ???곹븳 10,000媛?logger.SetDropPolicy(LogDropPolicy::Discard);  // 珥덇낵 ???쒕∼ (湲곕낯)
// logger.SetDropPolicy(LogDropPolicy::Block); // ?먮뒗 李⑤떒 ?湲?
// 濡쒓렇 異쒕젰
logger.Debug("Verbose message");
logger.Info("Server started on port 8080");
logger.Warn("Memory usage above 80%");
logger.Error("Database connection failed");
```

### JSON ?щ㎎ (ELK / Loki ?곕룞)

```cpp
logger.SetFormat(LogFormat::Json);
logger.SetField("service", "auth-server");
logger.SetField("env", "production");
logger.SetField("version", "1.2.3");

logger.Info("User logged in");
// 異쒕젰: {"ts":"2026-04-16 12:00:00.123","level":"INFO","msg":"User logged in",
//        "service":"auth-server","env":"production","version":"1.2.3"}

// ?꾨뱶 ?쒓굅
logger.RemoveField("env");
```

### 肄쒕갚 (?몃? 濡쒓렇 ?쒖뒪???곕룞)

```cpp
logger.SetOnLog([](LogLevel level, const std::string& msg) {
    if (level == LogLevel::Error)
        SendAlertToSlack(msg);
});
```

### 湲닿툒 ?뚮윭??(?щ옒???몃뱾????

```cpp
logger.Flush();          // ???몄뒪?댁뒪留?Logger::FlushAll();      // 紐⑤뱺 Logger ?몄뒪?댁뒪
```

---

## 4. Config ???ㅼ젙 愿由?
### INI ?뚯씪

```ini
; app.ini
[server]
host = 0.0.0.0
port = 8080

[auth]
secret = ENC:base64encodedEncryptedValue==
```

```cpp
#include "CoreKit/Config/Config.h"
using namespace CoreKit;

Config cfg;
cfg.Init();

// ?뷀샇?????ㅼ젙 (?뷀샇?붾맂 ?꾨뱶媛 ?덈뒗 寃쎌슦)
cfg.SetEncryptionKey("my-32-byte-aes256-key-12345678");

// ?뚯씪 濡쒕뱶
auto r = cfg.Load("app.ini");
if (!r.IsOK()) { /* 泥섎━ */ }

// 媛??쎄린
std::string host = cfg.GetString ("server", "host", "localhost");
int         port = cfg.GetInt    ("server", "port", 8080);
bool        tls  = cfg.GetBool   ("server", "tls",  false);
double      rate = cfg.GetDouble ("limits", "rate",  1.0);

// 媛??곌린 + ???cfg.Set("server", "port", "9090");
cfg.Save("app.ini");

// ?뷀샇?????cfg.SetEncrypted("auth", "secret", "my-plain-secret");
cfg.Save("app.ini");
// ??INI??ENC:base64... ?뺥깭濡???λ맖
```

### JSON ?뚯씪

```cpp
cfg.Load("config.json");  // ?뺤옣?먮줈 ?먮룞 ?щ㎎ 媛먯?
```

### ?뚯씪 媛먯떆 (?ル━濡쒕뱶)

```cpp
// 蹂寃?媛먯? ???먮룞 由щ줈??+ 肄쒕갚
cfg.SetOnChange([](const std::string& section, const std::string& key,
                   const std::string& newValue) {
    std::cout << "[" << section << "] " << key << " = " << newValue << "\n";
});
cfg.EnableWatcher(true);  // 諛깃렇?쇱슫??媛먯떆 ?쒖옉
```

---

## 5. TCPServer / TCPClient ??TCP ?듭떊

### TCPServer ??湲곕낯

```cpp
#include "CoreKit/Network/TCP/TCPServer.h"
#include "CoreKit/Network/TCP/TCPClient.h"
using namespace CoreKit;

TCPServer server;
server.Init();

server.SetOnConnected   ([](auto sess) {
    std::cout << "Connected: " << sess->GetRemoteIP() << "\n";
});
server.SetOnDisconnected([](auto sess) {
    std::cout << "Disconnected: " << sess->GetSessionID() << "\n";
});
server.SetOnReceived    ([](auto sess, const uint8_t* data, size_t size) {
    std::string msg(reinterpret_cast<const char*>(data), size);
    sess->Send(reinterpret_cast<const uint8_t*>(msg.data()), msg.size());  // Echo
});

server.Listen(8080);
```

### TCPServer ??TLS

```cpp
server.SetSecurityMode(SecurityMode::TLS);
server.SetCertificate("server.crt", "server.key");
server.Listen(8443);
```

### TCPServer ???꾨젅?대컢

```cpp
// 4諛붿씠??湲몄씠 ?꾨━?쎌뒪 ?꾨젅?대컢 (硫붿떆吏 寃쎄퀎 蹂댁옣)
server.SetFraming(FramingMode::LengthPrefix);

// 以?援щ텇???꾨젅?대컢
server.SetFraming(FramingMode::LineDelimited);
```

### TCPServer ??釉뚮줈?쒖틦?ㅽ듃 諛??몄뀡 愿由?
```cpp
// ?뱀젙 ?몄뀡???꾩넚
auto sessions = server.GetSessions();
for (auto& sess : sessions)
    sess->Send(data, size);

// ?꾩껜 ?곌껐 ?댁젣
server.DisconnectAll();

// ?꾩옱 ?곌껐 ??size_t count = server.GetSessionCount();

// ?쒕쾭 以묒?
server.Stop();
```

### TCPClient ??湲곕낯

```cpp
TCPClient client;
client.Init();

client.SetOnConnected   ([]() { std::cout << "Connected\n"; });
client.SetOnDisconnected([]() { std::cout << "Disconnected\n"; });
client.SetOnReceived    ([](const uint8_t* data, size_t size) {
    std::string msg(reinterpret_cast<const char*>(data), size);
    std::cout << "Received: " << msg << "\n";
});

client.Connect("127.0.0.1", 8080);
client.Send(reinterpret_cast<const uint8_t*>("Hello"), 5);
```

### TCPClient ??TLS + ?먮룞 ?ъ뿰寃?
```cpp
client.SetSecurityMode(SecurityMode::TLS);
client.SetVerifyCertificate(false);        // ?먯껜 ?쒕챸 ?몄쬆???덉슜

// ?먮룞 ?ъ뿰寃? 理쒕? 5?? 泥??湲?1珥?(?댄썑 2諛곗뵫, 理쒕? 30珥?
client.SetAutoReconnect(true, 5, 1000);

client.Connect("api.example.com", 443);
```

### TCPClient ??LengthPrefix ?꾨젅?대컢

```cpp
client.SetFraming(FramingMode::LengthPrefix);

// ?꾩넚 ???섎룞?쇰줈 4諛붿씠??湲몄씠 ?ㅻ뜑 異붽?
std::string payload = "Hello, Server!";
uint32_t len = static_cast<uint32_t>(payload.size());
std::vector<uint8_t> frame(4 + payload.size());
memcpy(frame.data(), &len, 4);
memcpy(frame.data() + 4, payload.data(), payload.size());
client.Send(frame.data(), frame.size());
```

---

## 6. UDPServer / UDPClient ??UDP ?듭떊

```cpp
#include "CoreKit/Network/UDP/UDPServer.h"
#include "CoreKit/Network/UDP/UDPClient.h"
using namespace CoreKit;

// ?? ?쒕쾭
UDPServer server;
server.Init();
server.SetOnReceived([](const uint8_t* data, size_t size,
                        const std::string& fromIP, int fromPort) {
    std::cout << "From " << fromIP << ":" << fromPort << "\n";
});
server.Bind(9000);

// ?? ?대씪?댁뼵??UDPClient client;
client.Init();
client.Send("255.255.255.255", 9000,
            reinterpret_cast<const uint8_t*>("Hello"), 5);
```

### 硫?곗틦?ㅽ듃

```cpp
// ?쒕쾭: 硫?곗틦?ㅽ듃 洹몃９ 媛??server.Bind(5000);
server.JoinMulticastGroup("239.0.0.1");
// ... ?곗씠???섏떊 ...
server.LeaveMulticastGroup("239.0.0.1");

// ?대씪?댁뼵?? 硫?곗틦?ㅽ듃 ?꾩넚
client.SetMulticastTTL(5);
client.SetMulticastInterface("eth0");   // ?명꽣?섏씠??吏??(?좏깮)
client.Send("239.0.0.1", 5000, data, size);
```

### 釉뚮줈?쒖틦?ㅽ듃

```cpp
client.EnableBroadcast(true);
client.Send("255.255.255.255", 9000, data, size);
```

---

## 7. HTTPClient ??HTTP(S) ?붿껌

```cpp
#include "CoreKit/Network/HTTPClient.h"
using namespace CoreKit;

HTTPClient http;
http.Init();

// 湲곕낯 ?ㅼ젙
http.SetTimeout(30000);             // 30珥?http.SetUserAgent("MyApp/1.0");
http.SetDefaultHeader("X-API-Key", "secret");
http.SetVerifyCertificate(true);
http.SetFollowRedirects(true, 5);
```

### ?숆린 ?붿껌

```cpp
HTTPHeaders headers = {{"Accept", "application/json"}};

auto r = http.Get("https://api.example.com/users", headers);
if (r.IsOK()) {
    std::cout << r.Value().statusCode << "\n";   // 200
    std::cout << r.Value().body << "\n";
}

// POST
auto pr = http.Post("https://api.example.com/users",
                    R"({"name":"Alice"})",
                    {{"Content-Type", "application/json"}});
```

### 鍮꾨룞湲?(肄쒕갚)

```cpp
http.GetAsync("https://api.example.com/data", {},
    [](Result<HTTPResponse> r) {
        if (r.IsOK())
            processData(r.Value().body);
    });
```

### Future API (std::future)

```cpp
auto future = http.GetFuture("https://api.example.com/data");

// ?ㅻⅨ ?묒뾽 ?섑뻾 ...

auto r = future.get();
if (r.IsOK()) {
    auto& resp = r.Value();
    std::cout << resp.statusCode << " " << resp.body << "\n";
}
```

### ?щ윭 ?붿껌 蹂묐젹 ?ㅽ뻾

```cpp
auto f1 = http.GetFuture("https://api.example.com/users");
auto f2 = http.GetFuture("https://api.example.com/products");
auto f3 = http.GetFuture("https://api.example.com/orders");

auto r1 = f1.get();
auto r2 = f2.get();
auto r3 = f3.get();
```

---

## 8. WSClient ??WebSocket

```cpp
#include "CoreKit/Network/WSClient.h"
using namespace CoreKit;

WSClient ws;
ws.Init();

ws.SetOnConnected   ([]() {
    std::cout << "WebSocket connected\n";
});
ws.SetOnMessage     ([](bool isBinary, const uint8_t* data, size_t size) {
    if (!isBinary) {
        std::string msg(reinterpret_cast<const char*>(data), size);
        std::cout << "Received: " << msg << "\n";
    }
});
ws.SetOnDisconnected([](int code, const std::string& reason) {
    std::cout << "Disconnected: " << code << " " << reason << "\n";
});
ws.SetOnError       ([](const std::string& err) {
    std::cerr << "Error: " << err << "\n";
});

// TLS 鍮꾧?利?(?먯껜 ?쒕챸 ?몄쬆??
ws.SetVerifyCertificate(false);
ws.SetConnectTimeout(10000);

// ?곌껐 (wss:// = TLS, ws:// = ?됰Ц)
auto r = ws.Connect("wss://echo.websocket.org/");
if (!r.IsOK()) { /* 泥섎━ */ }

// ?꾩넚
ws.SendText("Hello WebSocket!");
ws.SendBinary(binaryData, binarySize);
ws.Ping("heartbeat");

// ?먮룞 ?ъ뿰寃?(?ㅽ듃?뚰겕 ?쒕떒 ??
ws.SetAutoReconnect(true, 5, 1000);

// 異붽? ?ㅻ뜑 (?몄쬆 ?좏겙 ??
ws.SetExtraHeader("Authorization", "Bearer " + token);
ws.Connect("wss://api.example.com/ws");

ws.Disconnect();
```

---

## 9. IPCServer / IPCClient ???꾨줈?몄뒪 媛??듭떊

Named Pipe (Windows) / Unix Domain Socket (POSIX) 湲곕컲?쇰줈 ?숈씪??API瑜??ъ슜?⑸땲??  
硫붿떆吏??4諛붿씠??LE 湲몄씠 ?꾨━?쎌뒪濡??먮룞 ?꾨젅?대컢?⑸땲??

```cpp
#include "CoreKit/Network/IPC/IPCServer.h"
#include "CoreKit/Network/IPC/IPCClient.h"
using namespace CoreKit;

// ?? ?쒕쾭
IPCServer server;
server.Init();
server.SetOnClientConnected   ([]() { std::cout << "IPC client connected\n"; });
server.SetOnClientDisconnected([]() { std::cout << "IPC client disconnected\n"; });
server.SetOnReceived([&server](const uint8_t* data, size_t size) {
    server.Send(data, size);  // Echo
});
server.Listen("my_service");   // Windows: \\.\pipe\my_service
                               // POSIX:   /tmp/my_service.sock

// ?? ?대씪?댁뼵??IPCClient client;
client.Init();
client.SetOnReceived([](const uint8_t* data, size_t size) {
    std::string msg(reinterpret_cast<const char*>(data), size);
    std::cout << "IPC reply: " << msg << "\n";
});
client.Connect("my_service");
client.Send(reinterpret_cast<const uint8_t*>("ping"), 4);
```

---

## 10. FTPClient / SFTPClient ???뚯씪 ?꾩넚

```cpp
#include "CoreKit/Network/FTPClient.h"
#include "CoreKit/Network/SFTPClient.h"
using namespace CoreKit;

// ?? FTP
FTPClient ftp;
ftp.Init();
ftp.SetPassiveMode(true);
ftp.Connect("ftp.example.com", 21, "user", "password");

// ?낅줈??/ ?ㅼ슫濡쒕뱶
ftp.Upload("local.txt", "/remote/path/local.txt",
           [](uint64_t done, uint64_t total) {
               std::cout << done << "/" << total << "\n";
           });
ftp.Download("/remote/path/file.txt", "local_copy.txt");

// ?붾젆?곕━ 紐⑸줉
auto files = ftp.ListDirectory("/remote/path");
if (files.IsOK()) {
    for (const auto& f : files.Value())
        std::cout << f.name << " (" << f.size << ")\n";
}
ftp.Disconnect();

// ?? SFTP (SSH)
SFTPClient sftp;
sftp.Init();
sftp.Connect("sftp.example.com", 22, "user", "password");
// ?먮뒗 ???몄쬆
sftp.ConnectWithKey("sftp.example.com", 22, "user",
                    "~/.ssh/id_rsa", "passphrase");
sftp.Upload("local.bin", "/home/user/remote.bin");
sftp.Disconnect();
```

---

## 11. MetricsCollector ??硫뷀듃由?
### ?깅줉 諛??섏쭛

```cpp
#include "CoreKit/Metrics/MetricsCollector.h"
using namespace CoreKit;

MetricsCollector mc;
mc.Init();

// Counter: ?⑥“ 利앷? (?붿껌 ?? ?먮윭 ????
auto requests = mc.RegisterCounter("http_requests_total", "Total HTTP requests");
requests->Inc();
requests->Add(5.0);

// Gauge: ?꾩옱 媛?(?곌껐 ?? 硫붾え由??ъ슜????
auto conns = mc.RegisterGauge("active_connections", "Active TCP connections");
conns->Set(42.0);
conns->Inc();
conns->Dec();

// Gauge ??? 紐⑤뱶 肄쒕갚 (Render ?쒕쭏???먮룞 媛깆떊)
auto mem = mc.RegisterGauge("memory_bytes", "Current memory usage");
mem->SetCollector([]() {
    return static_cast<double>(getCurrentMemoryBytes());
});

// Histogram: 遺꾪룷 痢≪젙 (?덉씠?댁떆, ?붿껌 ?ш린 ??
auto latency = mc.RegisterHistogram("http_latency_seconds", "Request latency",
                                    {0.005, 0.01, 0.025, 0.05, 0.1, 0.25, 0.5, 1.0});
latency->Observe(0.042);  // 媛??붿껌留덈떎 ?몄텧

// Summary: 遺꾩쐞??(理쒓렐 1024媛?愿痢↔컪 湲곕컲)
auto duration = mc.RegisterSummary("rpc_duration_seconds", "RPC duration", 1024);
duration->Observe(0.18);
```

### 議고쉶

```cpp
auto c = mc.GetCounter("http_requests_total");
if (c) std::cout << c->Value() << "\n";

auto h = mc.GetHistogram("http_latency_seconds");
if (h) {
    std::cout << "p50=" << h->BucketCount(0.05) << "\n";
    std::cout << "count=" << h->Count() << "\n";
    std::cout << "sum=" << h->Sum() << "\n";
}

auto s = mc.GetSummary("rpc_duration_seconds");
if (s) {
    std::cout << "p50=" << s->Quantile(0.5) << "\n";
    std::cout << "p99=" << s->Quantile(0.99) << "\n";
}
```

### Prometheus ?띿뒪???뚮뜑留?
```cpp
std::string text = mc.Render();
// # HELP http_requests_total Total HTTP requests
// # TYPE http_requests_total counter
// http_requests_total 42.000000
// # TYPE http_latency_seconds histogram
// http_latency_seconds_bucket{le="0.005"} 5
// ...
// http_latency_seconds_bucket{le="+Inf"} 100
// http_latency_seconds_sum 12.345000
// http_latency_seconds_count 100
```

### HTTP ?쒕쾭 (`/metrics`, `/health`)

```cpp
// ?ъ뒪泥댄겕 ?깅줉
mc.RegisterHealthCheck("database", []() {
    return db.Ping().IsOK();
});
mc.RegisterHealthCheck("redis", []() {
    return redis.IsConnected();
});

// HTTP ?쒕쾭 ?쒖옉
mc.StartServer(9090);
// GET http://localhost:9090/metrics ??Prometheus ?띿뒪??// GET http://localhost:9090/health  ??{"status":"ok","checks":{"database":"ok","redis":"ok"}}
// ?섎굹?쇰룄 fail ??{"status":"degraded",...} + HTTP 503

mc.StopServer();
```

---

## 12. CircuitBreaker ???쒗궥 釉뚮젅?댁빱

?곗냽 ?ㅽ뙣媛 ?꾧퀎媛믪쓣 珥덇낵?섎㈃ ?붿껌??李⑤떒(Open)?섍퀬, ?쇱젙 ?쒓컙 ??蹂듦뎄瑜??쒕룄(HalfOpen)?⑸땲??

```cpp
#include "CoreKit/Utils/CircuitBreaker.h"
using namespace CoreKit;

CircuitBreaker cb;
cb.SetFailureThreshold(5);   // 5???곗냽 ?ㅽ뙣 ??Open
cb.SetResetTimeout(30000);   // 30珥???HalfOpen ?쒕룄
cb.SetSuccessThreshold(2);   // HalfOpen?먯꽌 2???깃났 ??Closed

// 蹂댄샇???몄텧
auto result = cb.Call<Result<HTTPResponse>>([&]() {
    return http.Get("https://api.example.com/data");
});

if (!result.IsOK()) {
    auto code = static_cast<ErrorCode>(result.Code());
    if (code == ErrorCode::CircuitOpen)
        std::cerr << "Circuit is open, request rejected\n";
    else
        std::cerr << "Request failed: " << result.Error() << "\n";
}

// ?곹깭 議고쉶
switch (cb.GetState()) {
    case CircuitBreaker::State::Closed:   /* ?뺤긽 */  break;
    case CircuitBreaker::State::Open:     /* 李⑤떒 以?*/ break;
    case CircuitBreaker::State::HalfOpen: /* 蹂듦뎄 以?*/ break;
}

// 媛뺤젣 蹂듦뎄 (湲닿툒 ??
cb.Reset();
```

---

## 13. RateLimiter ???띾룄 ?쒗븳

?좏겙 踰꾪궥 ?뚭퀬由ъ쬁?쇰줈 珥덈떦 ?붿껌 ?섎? ?쒗븳?⑸땲??

```cpp
#include "CoreKit/Utils/RateLimiter.h"
using namespace CoreKit;

RateLimiter limiter;
limiter.SetRate(100, std::chrono::seconds(1));  // 珥덈떦 100??
// 鍮꾩감??(?쒕룄 珥덇낵 ??利됱떆 false)
if (!limiter.TryAcquire()) {
    return Result<void>(ErrorCode::RateLimited, "Too many requests");
}

// 李⑤떒 ?湲?(怨듦컙???앷만 ?뚭퉴吏 ?湲?
limiter.Acquire();

// ??꾩븘???湲?(理쒕? 500ms)
bool ok = limiter.Acquire(1, std::chrono::milliseconds(500));
if (!ok) { /* ??꾩븘??*/ }

// ?꾩옱 媛???좏겙 ??size_t avail = limiter.Available();

// 由ъ뀑 (?좏겙 ?꾩쟾 ?뚮났)
limiter.Reset();
```

---

## 14. Retry ???ъ떆??
吏??諛깆삤?꾩? 吏?곕? 吏?먰븯???ъ떆???좏떥由ы떚?낅땲??

```cpp
#include "CoreKit/Utils/Retry.h"
using namespace CoreKit;

Retry retry;
retry.SetMaxAttempts(3);      // 理쒕? 3???쒕룄 (珥덇린 1??+ ?ъ떆??2??
retry.SetBaseDelay(200);      // 泥??ъ떆??200ms ?湲?retry.SetMaxDelay(5000);      // 理쒕? 5珥?retry.SetJitter(true);        // 짹25% 臾댁옉??吏??異붽?

auto result = retry.Execute<Result<HTTPResponse>>([&]() {
    return http.Get("https://api.example.com/data");
});

if (!result.IsOK())
    std::cerr << "Failed after 3 attempts: " << result.Error() << "\n";
```

### CircuitBreaker + RateLimiter + Retry 議고빀

```cpp
CircuitBreaker cb;
RateLimiter    rl;
Retry          retry;

cb.SetFailureThreshold(5);
rl.SetRate(50);
retry.SetMaxAttempts(3);

auto callApi = [&]() -> Result<HTTPResponse> {
    if (!rl.TryAcquire())
        return Result<HTTPResponse>(ErrorCode::RateLimited, "Rate limited");

    return cb.Call<Result<HTTPResponse>>([&]() {
        return retry.Execute<Result<HTTPResponse>>([&]() {
            return http.Get("https://api.example.com/data");
        });
    });
};
```

---

## 15. EventBus ???대깽??踰꾩뒪

紐⑤뱢 媛?吏곸젒 李몄“ ?놁씠 ?대깽?몃줈 ?듭떊?섎뒗 Pub-Sub ?⑦꽩?낅땲??

```cpp
#include "CoreKit/Utils/EventBus.h"
using namespace CoreKit;

// ?대깽??援ъ“泥??뺤쓽 (?대뵒?쒕뱺 媛??
struct UserLoginEvent {
    std::string userId;
    std::string ipAddress;
};

struct NetworkErrorEvent {
    std::string component;
    std::string message;
    int retryCount;
};

EventBus bus;

// ?? 援щ룆
auto loginId = bus.Subscribe<UserLoginEvent>([](const UserLoginEvent& e) {
    std::cout << "User " << e.userId << " logged in from " << e.ipAddress << "\n";
});

auto errorId = bus.Subscribe<NetworkErrorEvent>([](const NetworkErrorEvent& e) {
    std::cerr << "[" << e.component << "] " << e.message << "\n";
});

// ?? 諛쒗뻾
bus.Publish(UserLoginEvent{"user-42", "192.168.1.100"});
bus.Publish(NetworkErrorEvent{"TCPClient", "Connection lost", 3});

// ?? 援щ룆?????뺤씤
size_t n = bus.SubscriberCount<UserLoginEvent>();  // 1

// ?? 援щ룆 ?댁젣
bus.Unsubscribe<UserLoginEvent>(loginId);

// ?? ?꾩껜 援щ룆 ?댁젣
bus.Clear();
```

---

## 16. ThreadPool / Timer ???ㅻ젅??
### ThreadPool

```cpp
#include "CoreKit/Thread/ThreadPool.h"
using namespace CoreKit;

ThreadPool pool;
pool.Init();
pool.SetThreadCount(4);   // 湲곕낯媛? CPU 肄붿뼱 ??
// ?묒뾽 ?ъ엯 (fire-and-forget)
pool.Post([]() {
    heavyComputation();
});

// 寃곌낵 諛섑솚 (std::future)
auto future = pool.Submit<int>([]() {
    return expensiveCalculation();
});
int result = future.get();

std::cout << "Pending tasks: " << pool.GetPendingCount() << "\n";
```

### Timer

```cpp
#include "CoreKit/Thread/Timer.h"
using namespace CoreKit;

Timer timer;
timer.Init();

// 諛섎났 ??대㉧ (1珥덈쭏??
TimerID id = timer.Schedule([]() {
    collectMetrics();
}, 1000);

// ?쇳쉶????대㉧ (3珥???1??
TimerID oneshot = timer.ScheduleOnce([]() {
    sendDelayedNotification();
}, 3000);

// 痍⑥냼
timer.Cancel(id);
timer.CancelAll();
```

---

## 17. MemoryPool / SlabPool ??硫붾え由??

### MemoryPool (怨좎젙 ?ш린)

```cpp
#include "CoreKit/Memory/MemoryPool.h"
using namespace CoreKit;

MemoryPool pool;
pool.Init();
// 湲곕낯 ?ㅼ젙? CMakeLists.txt ?먮뒗 Init ??援ъ꽦

// 踰꾪띁 ?띾뱷 (RAII: ?ㅼ퐫??醫낅즺 ???먮룞 諛섎궔)
{
    auto buf = pool.Acquire();  // std::shared_ptr<Buffer>
    if (buf) {
        memcpy(buf->data(), payload, size);
        sendData(buf->data(), size);
    }
}   // ???ш린???먮룞 諛섎궔

// ? ?곹깭
std::cout << "Available: " << pool.GetAvailableCount() << "\n";
std::cout << "Total:     " << pool.GetTotalCapacity() << "\n";

// ? ?뺤옣 肄쒕갚
pool.SetOnExpand([](size_t newSize) {
    logger.Info("MemoryPool expanded to " + std::to_string(newSize));
});
```

### SlabPool (?ㅼ쨷 ?ш린)

```cpp
#include "CoreKit/Memory/SlabPool.h"
using namespace CoreKit;

SlabPool slab;
slab.Init();

// ?붿껌 ?ш린 ?댁긽??理쒖냼 踰꾪궥 ?먮룞 ?좏깮
auto buf64  = slab.Acquire(64);    // 64諛붿씠???댁긽 踰꾪궥
auto buf512 = slab.Acquire(512);   // 512諛붿씠???댁긽 踰꾪궥
auto buf4k  = slab.Acquire(4096);  // 4KB ?댁긽 踰꾪궥
```

### MemoryPool Trim ??RSS ?붿씠 愿由?
```cpp
// ????좏쑕 踰꾪띁瑜?OS??諛섎궔?섏뿬 RSS 利앷?瑜??듭젣
pool.Trim();          // ?꾩옱 怡⑥뿉 ?덈뒗 ?좏쑕 踰꾪띁 ?꾩껜 諛섎궔
pool.Trim(8);         // 理쒕? 8媛쒕쭔 ?④린怨??섎㉧吏 諛섎궔

// 二쇨린??Trim ?⑦꽩 (??30珥?留덈떎 ?섎룞 ?몄텧)
timer.Schedule([&pool]() { pool.Trim(16); }, 30000);
```

---

## 18. AES256Cipher ???뷀샇??
```cpp
#include "CoreKit/Utils/AES256Cipher.h"
using namespace CoreKit;

AES256Cipher cipher;
cipher.Init("my-32-byte-key-must-be-exactly-32");  // ?뺥솗??32諛붿씠??
// AutoIV ?뷀샇??(IV瑜??뷀샇臾??욎뿉 ?먮룞 ?쎌엯)
std::string plaintext = "Sensitive data here";
auto enc = cipher.EncryptAutoIV(
    reinterpret_cast<const uint8_t*>(plaintext.data()),
    plaintext.size());

if (enc.IsOK()) {
    const auto& ciphertext = enc.Value();  // std::vector<uint8_t>

    // AutoIV 蹂듯샇??    auto dec = cipher.DecryptAutoIV(ciphertext.data(), ciphertext.size());
    if (dec.IsOK()) {
        std::string recovered(dec.Value().begin(), dec.Value().end());
        assert(recovered == plaintext);
    }
}

// 수동 IV 지정
uint8_t iv[16];
psa_generate_random(iv, 16);   // Mbed TLS 4.x 는 PSA Crypto 가 난수를 담당합니다
auto enc2 = cipher.Encrypt(plaintext.data(), plaintext.size(), iv);
auto dec2 = cipher.Decrypt(enc2.Value().data(), enc2.Value().size(), iv);
```

---

## 19. JsonUtil ??JSON ?좏떥

```cpp
#include "CoreKit/Utils/JsonUtil.h"
using namespace CoreKit;

// 吏곷젹??std::string json = JsonUtil::Stringify({
    {"name", "Alice"},
    {"age", "30"},
    {"city", "Seoul"}
}, /*pretty=*/true);

// ?뚯떛 ???됰㈃ 留?auto map = JsonUtil::ParseFlat(json);
if (map.IsOK()) {
    std::string name = map.Value().at("name");  // "Alice"
}

// ?⑥씪 媛?異붿텧
auto name = JsonUtil::GetString(json, "name");  // Result<string>
auto age  = JsonUtil::GetInt   (json, "age");   // Result<int64_t>
auto flag = JsonUtil::GetBool  (json, "active");

// 以묒꺽 寃쎈줈 ?먯깋
std::string nested = R"({"user":{"profile":{"email":"alice@example.com"}}})";
auto email = JsonUtil::GetNestedString(nested, {"user", "profile", "email"});
// email.Value() == "alice@example.com"

// HTTP ?먮윭 ?묐떟 ?뚯떛 (error / message / msg ???쒖꽌濡??먯깋)
std::string errJson = R"({"error":"invalid_token","code":401})";
std::string msg = JsonUtil::ParseErrorMessage(errJson, "Unknown error");
// msg == "invalid_token"

// ?좏슚??寃??bool ok = JsonUtil::IsValid(json);

// 諛붿씠??蹂??std::vector<uint8_t> bytes = JsonUtil::ToBytes(json);
std::string back = JsonUtil::FromBytes(bytes);
```

---

## 20. ?쒖뒪??紐⑤뱢

### SysInfo ???쒖뒪???뺣낫

```cpp
#include "CoreKit/System/SysInfo.h"
using namespace CoreKit;

SysInfo sysInfo;
sysInfo.Init();
sysInfo.Refresh();

auto& info = sysInfo.Get();
std::cout << "OS:      " << info.osVersion   << "\n";
std::cout << "CPU:     " << info.cpuName     << "\n";
std::cout << "Cores:   " << info.cpuCores    << "\n";
std::cout << "Memory:  " << info.totalMemoryBytes / (1024*1024) << " MB\n";
std::cout << "Exe:     " << info.executablePath << "\n";
```

### ProcessInfo ???꾩옱 ?꾨줈?몄뒪

```cpp
#include "CoreKit/System/ProcessInfo.h"
using namespace CoreKit;

ProcessInfo procInfo;
procInfo.Init();
auto snap = procInfo.GetSnapshot();

std::cout << "PID:    " << snap.pid << "\n";
std::cout << "Uptime: " << snap.uptimeSeconds << "s\n";
std::cout << "Memory: " << snap.memoryBytes / (1024*1024) << " MB\n";
std::cout << "CPU:    " << snap.cpuUsagePercent << "%\n";
```

### ProcessManager ???꾨줈?몄뒪 ?쒖뼱

```cpp
#include "CoreKit/System/ProcessManager.h"
using namespace CoreKit;

ProcessManager pm;
pm.Init();

auto procs = pm.Enumerate();
for (const auto& p : procs)
    std::cout << p.pid << " " << p.name << "\n";

pm.Terminate(1234);
pm.Suspend (1234);
pm.Resume  (1234);
pm.SetPriority(1234, ProcessPriority::High);
```

### Watchdog ???ㅻ젅??媛먯떆

```cpp
#include "CoreKit/Watchdog/Watchdog.h"
using namespace CoreKit;

Watchdog wd;
wd.Init();
wd.SetOnTimeout([](const std::string& threadName) {
    logger.Error("Thread '" + threadName + "' is not responding!");
    // CrashDump ?앹꽦, ?뚮┝ 諛쒖넚 ??});

// 媛먯떆???ㅻ젅?쒖뿉??wd.RegisterThread("worker-1", 5000);  // 5珥??댁뿉 Heartbeat ?놁쑝硫???꾩븘??
std::thread worker([&wd]() {
    while (running) {
        doWork();
        wd.Heartbeat("worker-1");  // 二쇨린?곸쑝濡??몄텧
    }
    wd.UnregisterThread("worker-1");
});
```

### CrashDump ???щ옒???ㅽ봽

```cpp
#include "CoreKit/Crash/CrashDump.h"
using namespace CoreKit;

CrashDump crash;
crash.Init();
crash.SetDumpPath("C:/logs/crashes");

// ?먮룞 ?깅줉 (SEH / POSIX ?쒓렇???몃뱾??
// Init() ?몄텧留뚯쑝濡??쒖꽦?붾맖

// ?섎룞 ?ㅽ봽 ?앹꽦
crash.CreateDump("manual_dump");
```

### NTP ???ㅽ듃?뚰겕 ?쒓컙 ?숆린??
```cpp
#include "CoreKit/Time/NTP.h"
using namespace CoreKit;

NTP ntp;
ntp.SetServer("pool.ntp.org", 123);
ntp.SetSyncIntervalMs(3600000);     // 1?쒓컙 二쇨린 ?숆린??ntp.SetMaxOffsetMs(3600 * 1000);    // 1?쒓컙 珥덇낵 ??嫄곕? (湲곕낯媛? DoS 諛⑹뼱)
ntp.SetOnSync([](int64_t offsetMs, bool ok) {
    if (ok)
        logger.Info("NTP synced, offset=" + std::to_string(offsetMs) + "ms");
    else
        logger.Warn("NTP sync failed");
});
ntp.Init();

// 利됱떆 ?숆린??auto r = ntp.Sync();
if (r.IsOK())
    std::cout << "Offset: " << ntp.GetOffsetMs() << "ms\n";

// KoD(Kiss-of-Death) 肄붾뱶 ?뺤씤
// "RATE" = 60珥?backoff 以? "DENY"/"RSTR" = ?곴뎄 嫄곕?, "" = ?뺤긽
std::string kod = ntp.GetLastKissCode();

// Shutdown()? condition_variable notify濡?利됱떆 SyncThread瑜?源⑥썙 醫낅즺
// intervalMs媛 1?쒓컙?대씪??利됯컖 諛섏쓳
ntp.Shutdown();
```

---

## 21. C-ABI ?명꽣?섏씠??
C ?명솚 怨듭쑀 ?쇱씠釉뚮윭由?`CoreKitC.dll` / `libCoreKitC.so`)瑜??ъ슜?⑸땲??

### Python ctypes ?덉떆

```python
import ctypes

lib = ctypes.CDLL("CoreKitC.dll")  # Windows
# lib = ctypes.CDLL("./libCoreKitC.so")  # Linux

# ????ㅼ젙
lib.CK_GetLastError.restype = ctypes.c_char_p
lib.CK_Logger_Create.restype = ctypes.c_void_p
lib.CK_Logger_Info.argtypes  = [ctypes.c_void_p, ctypes.c_char_p]

# 珥덇린??lib.CK_Library_RegisterBuiltins()
lib.CK_Library_Init(b"Logger,Config")

# 濡쒓굅 ?ъ슜
logger = lib.CK_Logger_Create()
lib.CK_Logger_SetLogPath(logger, b"C:/logs/app.log")
lib.CK_Logger_Info(logger, b"Hello from Python")
lib.CK_Logger_Destroy(logger)

# ?뺣━
lib.CK_Library_Shutdown()
```

### C# P/Invoke ?덉떆

```csharp
using System.Runtime.InteropServices;

class CoreKitWrapper
{
    [DllImport("CoreKitC.dll")]
    public static extern void CK_Library_RegisterBuiltins();

    [DllImport("CoreKitC.dll", CharSet = CharSet.Ansi)]
    public static extern void CK_Library_Init(string modules);

    [DllImport("CoreKitC.dll")]
    public static extern IntPtr CK_Logger_Create();

    [DllImport("CoreKitC.dll", CharSet = CharSet.Ansi)]
    public static extern void CK_Logger_Info(IntPtr logger, string msg);

    [DllImport("CoreKitC.dll")]
    public static extern void CK_Logger_Destroy(IntPtr logger);

    [DllImport("CoreKitC.dll")]
    public static extern void CK_Library_Shutdown();
}

// ?ъ슜
CoreKitWrapper.CK_Library_RegisterBuiltins();
CoreKitWrapper.CK_Library_Init("Logger");
var logger = CoreKitWrapper.CK_Logger_Create();
CoreKitWrapper.CK_Logger_Info(logger, "Hello from C#");
CoreKitWrapper.CK_Logger_Destroy(logger);
CoreKitWrapper.CK_Library_Shutdown();
```

### ?먮윭 泥섎━ (C-ABI)

```c
void* client = CK_TCPClient_Create();
if (CK_TCPClient_Connect(client, "127.0.0.1", 8080) != 0) {
    const char* err = CK_GetLastError();
    fprintf(stderr, "Connect failed: %s\n", err);
}
CK_TCPClient_Destroy(client);
```

---

## ?꾩껜 ?덉떆 ???쒕쾭 ?좏뵆由ъ??댁뀡

?ㅼ쓬? CoreKit??二쇱슂 紐⑤뱢??議고빀???ㅼ젣?곸씤 ?덉떆?낅땲??

```cpp
#include "CoreKit/CoreKit.h"
using namespace CoreKit;

int main()
{
    auto& ck = CoreKit::Instance();
    CoreKit::RegisterBuiltins();
    ck.Init({"Logger", "Config", "TCPServer", "MetricsCollector"});

    // ?? 濡쒓굅 ?ㅼ젙
    auto* logger = ck.Get<Logger>();
    logger->SetFormat(LogFormat::Json);
    logger->SetField("service", "my-server");
    logger->SetLogPath("logs/server.log");
    logger->SetMaxFileSize(50 * 1024 * 1024);

    // ?? ?ㅼ젙 濡쒕뱶
    auto* cfg = ck.Get<Config>();
    cfg->Load("config.ini");
    int port = cfg->GetInt("server", "port", 8080);
    cfg->EnableWatcher(true);

    // ?? 硫뷀듃由?    auto* mc = ck.Get<MetricsCollector>();
    auto reqCounter = mc->RegisterCounter("requests_total", "Total requests");
    auto latency    = mc->RegisterHistogram("request_latency_seconds", "Latency",
                                            {0.01, 0.05, 0.1, 0.5, 1.0});
    mc->RegisterHealthCheck("server", []() { return true; });
    mc->StartServer(9090);

    // ?? TCP ?쒕쾭
    auto* server = ck.Get<TCPServer>();
    server->SetFraming(FramingMode::LengthPrefix);
    server->SetOnReceived([&](auto sess, const uint8_t* data, size_t size) {
        auto start = std::chrono::steady_clock::now();
        reqCounter->Inc();

        // ?붿껌 泥섎━...
        sess->Send(data, size);  // Echo

        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                           std::chrono::steady_clock::now() - start).count();
        latency->Observe(elapsed / 1000.0);
    });
    server->Listen(port);

    logger->Info("Server started on port " + std::to_string(port));

    // ?ㅽ뻾 ?좎?
    std::cin.get();

    ck.Shutdown();
    return 0;
}
```


---

## 22. Mail 紐⑤뱢 (SMTP/POP3/IMAP)

CoreKit??硫붿씪 紐⑤뱢? SMTP(蹂대궡湲?諛쏄린), POP3(?쎄린), IMAP(?쎄린/?대뜑/寃????紐⑤몢 吏?먰빀?덈떎.
`MailReader`瑜??ъ슜?섎㈃ ?쒕쾭???꾨줈?좎퐳???먮룞?쇰줈 媛먯??⑸땲??

### 硫붿씪 蹂대궡湲?(SMTPClient)

```cpp
#include "CoreKit/Network/Mail/SMTPClient.h"

SMTPClient client;
client.Init();
client.SetTimeout(10000);
client.Connect("smtp.example.com", 587);
client.Authenticate("user@example.com", "password");

MailMessage msg;
msg.from    = {"蹂대궡?붿궗??, "user@example.com"};
msg.to      = {{"諛쏅뒗?щ엺", "recv@example.com"}};
msg.subject = "?덈뀞?섏꽭??;
msg.body    = "CoreKit?먯꽌 蹂대궦 硫붿씪?낅땲??";
// msg.isHTML = true;  // HTML 蹂몃Ц ??
auto r = client.Send(msg);
if (r.IsError()) std::cerr << r.Error();

client.Disconnect();
client.Shutdown();
```

### 鍮꾨룞湲?諛쒖넚

```cpp
// 肄쒕갚 諛⑹떇
client.SendAsync(msg, [](Result<void> r) {
    if (r.IsOK()) std::cout << "?꾩넚 ?꾨즺\n";
});

// std::future 諛⑹떇
auto future = client.SendFuture(msg);
auto result = future.get();
```

### 硫붿씪 ?섏떊 ?쒕쾭 (SMTPServer)

```cpp
#include "CoreKit/Network/Mail/SMTPServer.h"

SMTPServer server;
server.Init();
server.SetServerName("MyMailServer");
server.SetMailboxPath("./mailbox");  // ?섏떊??硫붿씪 ?먮룞 ???
server.SetOnMailReceived([](const MailMessage& msg) {
    std::cout << "From: " << msg.from.address << "\n";
    std::cout << "Subject: " << msg.subject << "\n";
    std::cout << "Body: " << msg.body << "\n";
});

server.Listen(25);  // ?ы듃 25?먯꽌 硫붿씪 ?섏떊 ?湲?```

### POP3 ?쒕쾭 (硫붿씪 ?쎄린 ?쒓났)

```cpp
#include "CoreKit/Network/Mail/POP3Server.h"

POP3Server pop3;
pop3.Init();
pop3.SetMailboxPath("./mailbox");  // SMTPServer? 媛숈? 寃쎈줈
pop3.SetAuthCallback([](const std::string& user, const std::string& pass) {
    return user == "admin@example.com" && pass == "secret";
});
pop3.Listen(110);
```

吏??紐낅졊?? `USER` `PASS` `STAT` `LIST` `RETR` `DELE` `QUIT` `NOOP` `RSET` `TOP` `UIDL` `CAPA`

### IMAP ?쒕쾭 (硫붿씪 ?쎄린/?대뜑/寃???쒓났)

```cpp
#include "CoreKit/Network/Mail/IMAPServer.h"

IMAPServer imap;
imap.Init();
imap.SetMailboxPath("./mailbox");  // SMTPServer? 媛숈? 寃쎈줈
imap.SetAuthCallback([](const std::string& user, const std::string& pass) {
    return user == "admin@example.com" && pass == "secret";
});
imap.Listen(143);
```

吏??紐낅졊?? `CAPABILITY` `LOGIN` `LOGOUT` `SELECT` `EXAMINE` `CREATE` `DELETE`
`RENAME` `LIST` `LSUB` `STATUS` `FETCH` `STORE` `SEARCH` `COPY` `CLOSE`
`EXPUNGE` `NOOP` `APPEND`

### 硫붿씪 ?쎄린 ?대씪?댁뼵??(?꾨줈?좎퐳 ?먮룞 媛먯?)

`MailReader`???쒕쾭???묒냽????greeting??遺꾩꽍?섏뿬 POP3/IMAP???먮룞 ?먮퀎?⑸땲??

```cpp
#include "CoreKit/Network/Mail/MailReader.h"

MailReader reader;
reader.Init();
reader.SetTimeout(5000);

// ?묒냽 ???꾨줈?좎퐳 ?먮룞 媛먯?
reader.Connect("mail.example.com", 110);  // POP3??寃쎌슦
// reader.Connect("mail.example.com", 143);  // IMAP??寃쎌슦

auto protocol = reader.GetDetectedProtocol();
// MailProtocol::POP3 ?먮뒗 MailProtocol::IMAP

reader.Login("user@example.com", "password");

// ?듯빀 API ??POP3/IMAP 紐⑤몢 ?숈씪?섍쾶 ?ъ슜
auto status = reader.GetStatus();    // 硫붿씪 ?? 珥??ш린
auto mails  = reader.ListMails();    // 硫붿씪 紐⑸줉
auto msg    = reader.FetchMail(1);   // 1踰?硫붿씪 ?꾩껜 ?쎄린
auto hdr    = reader.FetchHeader(1); // ?ㅻ뜑留??쎄린
reader.DeleteMail(1);                // 硫붿씪 ??젣

// IMAP ?꾩슜 湲곕뒫 (POP3?먯꽌 ?몄텧 ???먮윭 諛섑솚)
auto folders = reader.ListFolders();
reader.SelectFolder("Sent");
auto results = reader.SearchMails("ALL");

reader.Disconnect();
reader.Shutdown();
```

### ?꾩껜 硫붿씪 ?쒕쾭 援ъ꽦 ?덉떆

```cpp
// 3媛??쒕쾭瑜??숈떆???댁쁺?섏뿬 ?꾩쟾??硫붿씪 ?쒕쾭瑜?援ъ꽦?⑸땲??
// ??紐⑤뱢??媛숈? mailbox 寃쎈줈瑜?怨듭쑀?⑸땲??

const std::string MAILBOX = "./mailbox";

// 1. 硫붿씪 ?섏떊 (SMTP)
SMTPServer smtp;
smtp.Init();
smtp.SetMailboxPath(MAILBOX);
smtp.Listen(25);

// 2. POP3 ?쎄린 ?쒓났
POP3Server pop3;
pop3.Init();
pop3.SetMailboxPath(MAILBOX);
pop3.SetAuthCallback(myAuthFunc);
pop3.Listen(110);

// 3. IMAP ?쎄린 ?쒓났
IMAPServer imap;
imap.Init();
imap.SetMailboxPath(MAILBOX);
imap.SetAuthCallback(myAuthFunc);
imap.Listen(143);

// ?댁젣 ?몃? 硫붿씪 ?대씪?댁뼵??Outlook, Thunderbird ???먯꽌
// SMTP濡?硫붿씪??蹂대궡怨? POP3/IMAP?쇰줈 硫붿씪???쎌쓣 ???덉뒿?덈떎.
```

### MailMessage 援ъ“泥?
```cpp
struct MailMessage
{
    MailAddress              from;       // 諛쒖떊??    std::vector<MailAddress> to;         // ?섏떊??    std::vector<MailAddress> cc;         // 李몄“
    std::string             subject;    // ?쒕ぉ (UTF-8 ?먮룞 ?몄퐫??
    std::string             body;       // 蹂몃Ц
    bool                    isHTML;     // true: text/html, false: text/plain
    std::string             date;       // RFC 2822 ?좎쭨 (鍮?寃쎌슦 ?먮룞 ?앹꽦)
    std::string             messageId;  // Message-ID (鍮?寃쎌슦 ?먮룞 ?앹꽦)

    std::string ToRFC2822() const;                             // RFC 2822 ?щ㎎ ?앹꽦
    static Result<MailMessage> ParseFromRaw(const std::string& raw); // ?뚯떛
};
```

