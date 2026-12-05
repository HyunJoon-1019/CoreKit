#pragma once
#include "IModule.h"
#include <string>
#include <vector>
#include <functional>
#include <cstdint>
#include <memory>
#include <atomic>
#include <mutex>
#include "Utils/Result.h"

namespace CoreKit
{
    // ================================================================
    // Typedefs & Enums
    // ================================================================

    typedef uint8_t BYTE;

    using ModuleID = std::string;

    enum class ModuleStatus
    {
        Active,         // Enabled and initialized successfully
        AutoEnabled,    // Automatically enabled due to dependency
        Inactive,       // Not requested
        Failed,         // Initialization failed
    };

    enum class LogLevel
    {
        Debug,
        Info,
        Warn,
        Error,
    };

    enum class SocketMode
    {
        Sync,
        Async,
    };

    enum class SecurityMode
    {
        Plain,      // No encryption
        TLS,        // MbedTLS (TCP/UDP)
    };

    enum class ConfigFormat
    {
        INI,
        JSON,
    };

    enum class NotificationPriority
    {
        Low,
        Normal,
        High,
    };

    /**
     * @brief TCP 수신 데이터 프레이밍 모드 (TCPClient / TCPServer 공용)
     * - Raw           : 프레이밍 없음, 수신 즉시 콜백 (기본값)
     * - LengthPrefix  : 4바이트(LE) 길이 프리픽스로 완전한 메시지 조립
     * - LineDelimited : '\\n' 구분자로 한 줄 조립
     */
    enum class FramingMode
    {
        Raw,
        LengthPrefix,
        LineDelimited,
    };

    /**
     * @brief 구조화된 에러 코드.
     *
     * Result<T>의 Error() 문자열과 함께 사용합니다.
     * Code()로 코드 기반 분기를 하고, Error()로 사람이 읽을 메시지를 얻습니다.
     */
    enum class ErrorCode : int
    {
        None              = 0,
        Unknown,
        NotInitialized,
        AlreadyInitialized,
        InvalidArgument,
        NotFound,
        ParseError,
        IoError,
        PermissionDenied,
        // 네트워크
        ConnectionRefused,
        ConnectionTimeout,
        ConnectionLost,
        TLSHandshakeFailed,
        DNSResolutionFailed,
        // 복원력
        CircuitOpen,
        RateLimited,
        MaxRetriesExceeded,
        // NAT / Discovery
        NATDiscoveryFailed,
        PortMappingFailed,
        STUNQueryFailed,
        MDNSError,
        DDNSUpdateFailed,
        ACMEError,
        NotSupported,
    };


    // ================================================================
    // Notify Structs
    // ================================================================

    struct COREKIT_API NotificationAction
    {
        std::string id;       // 버튼 식별자 (콜백에서 전달됨)
        std::string label;    // 버튼 표시 텍스트
    };

    struct COREKIT_API TrayMenuItem
    {
        std::string id;               // 메뉴 항목 식별자
        std::string label;            // 표시 텍스트 (separator=true이면 무시)
        bool        separator = false; // true이면 구분선으로 렌더링
        bool        enabled   = true;  // false이면 비활성화 (회색)
        bool        checked   = false; // true이면 체크마크 표시
    };

    // ================================================================
    // Structs
    // ================================================================

    struct COREKIT_API ModuleState
    {
        ModuleID     module;
        ModuleStatus status;
        std::string  name;
        std::string  message;   // Failure reason or auto-enable reason
    };

    struct COREKIT_API FileInfo
    {
        std::string  name;
        std::string  path;
        uint64_t     size        = 0;
        bool         isDirectory = false;
        std::string  lastModified;
    };

    struct COREKIT_API SystemInfo
    {
        std::string  osVersion;
        std::string  osBuild;
        std::string  cpuName;
        uint32_t     cpuCores         = 0;
        uint64_t     totalMemoryBytes = 0;
        std::string  executablePath;
        std::string  executableName;
    };

    struct COREKIT_API ProcessSnapshot
    {
        uint32_t pid              = 0;
        uint64_t uptimeSeconds    = 0;
        uint64_t memoryBytes      = 0;
        double   cpuUsagePercent  = 0.0;
    };

    struct COREKIT_API MemorySnapshot
    {
        uint64_t workingSetBytes     = 0;
        uint64_t privateUsageBytes   = 0;
        uint64_t peakWorkingSetBytes = 0;
        uint64_t virtualMemoryBytes  = 0;
        uint64_t pageFaults          = 0;
    };


    // ================================================================
    // Type Aliases — containers
    // ================================================================

    using ModuleStateList = std::vector<ModuleState>;
    using FileInfoList    = std::vector<FileInfo>;


    // ================================================================
    // Type Aliases — callbacks
    // ================================================================

    using LogCallback             = std::function<void(LogLevel, const std::string&)>;
    using ToastActivatedCallback  = std::function<void(const std::string& actionId)>;
    using ToastDismissedCallback  = std::function<void()>;
    using TrayClickCallback       = std::function<void()>;
    using TrayMenuCallback        = std::function<void(const std::string& itemId)>;
    using WatchdogCallback      = std::function<void(const std::string& threadName)>;
    using MemoryWarningCallback = std::function<void(const MemorySnapshot&)>;
    using NTPSyncCallback       = std::function<void(bool success, int64_t offsetMs)>;
    using ConfigChangeCallback  = std::function<void(const std::string& section,
                                                     const std::string& key,
                                                     const std::string& value)>;
    using ProgressCallback      = std::function<void(uint64_t transferred, uint64_t total)>;
    using ErrorCallback         = std::function<void(const std::string& message)>;

    class TCPSession;

    using TCPConnectedCallback    = std::function<void(std::shared_ptr<TCPSession>)>;
    using TCPDisconnectedCallback = std::function<void(std::shared_ptr<TCPSession>)>;
    using TCPServerRecvCallback   = std::function<void(std::shared_ptr<TCPSession>,
                                                       const uint8_t*, size_t)>;
    using TCPClientRecvCallback   = std::function<void(const uint8_t*, size_t)>;
    using TCPClientCallback       = std::function<void()>;

    using UDPServerRecvCallback   = std::function<void(const uint8_t*, size_t,
                                                       const std::string& fromIP, int fromPort)>;
    using UDPClientRecvCallback   = std::function<void(const uint8_t*, size_t,
                                                       const std::string& fromIP, int fromPort)>;

    using TimerCallback  = std::function<void()>;
    using TimerID        = uint32_t;
    using IPCRecvCallback = std::function<void(const uint8_t* data, size_t size)>;
}

