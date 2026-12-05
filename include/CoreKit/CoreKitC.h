#pragma once
/**
 * @file CoreKitC.h
 * @brief CoreKit C-ABI Export Layer — Full Coverage
 *
 * Provides an extern "C" interface for every CoreKit module so that
 * Python (ctypes/cffi), C# (P/Invoke), Go (cgo), Rust (bindgen/FFI),
 * and any plain-C consumers can use CoreKit without a C++ compiler.
 *
 * CMake option: -DCOREKIT_EXPORT_C_ABI=ON  (default OFF)
 *
 * ### Lifetime conventions
 *  - Every CK_Create*() returns a heap-allocated opaque handle (void*).
 *  - The matching CK_*_Destroy() shuts the object down and frees memory.
 *  - Strings returned by CK_* functions are valid until the NEXT call to
 *    the same function on ANY thread (thread-local buffers are used).
 *  - TCPSession void* pointers passed to Connected/Disconnected/Received
 *    callbacks are *borrowed* — valid only for that callback invocation.
 *    Call CK_TCPSession_Retain() to extend the lifetime, and
 *    CK_TCPSession_Release() when done.
 *
 * ### Error handling
 *  - Functions that can fail return int (0 = OK, -1 = error) or nullptr.
 *  - Call CK_GetLastError() (thread-local) for the reason string.
 */

#ifndef COREKIT_C_API
#  if defined(_WIN32) || defined(__CYGWIN__)
#    ifdef COREKIT_C_EXPORTS
#      define COREKIT_C_API __declspec(dllexport)
#    else
#      define COREKIT_C_API __declspec(dllimport)
#    endif
#  else
#    define COREKIT_C_API __attribute__((visibility("default")))
#  endif
#endif

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ================================================================
 * C-compatible POD structs
 * ================================================================ */

typedef struct {
    char     osVersion[256];
    char     osBuild[256];
    char     cpuName[256];
    uint32_t cpuCores;
    uint64_t totalMemoryBytes;
    char     executablePath[512];
    char     executableName[256];
} CK_SystemInfo;

typedef struct {
    uint32_t pid;
    uint64_t uptimeSeconds;
    uint64_t memoryBytes;
    double   cpuUsagePercent;
} CK_ProcessSnapshot;

typedef struct {
    uint64_t workingSetBytes;
    uint64_t privateUsageBytes;
    uint64_t peakWorkingSetBytes;
    uint64_t virtualMemoryBytes;
    uint64_t pageFaults;
} CK_MemorySnapshot;

typedef struct {
    int      protocol;        /* 0=TCP, 1=UDP */
    char     localIP[64];
    uint32_t localPort;
    char     remoteIP[64];
    uint32_t remotePort;
    int      state;           /* maps to CoreKit::NetState enum value */
    uint32_t owningPid;
} CK_NetConnection;

typedef struct {
    char     name[512];
    char     path[512];
    uint64_t size;
    int      isDirectory;     /* 1=true, 0=false */
    char     lastModified[64];
} CK_FileInfo;


/* ================================================================
 * C callback typedefs
 * ================================================================ */

/** Logger callback: level 0=Debug 1=Info 2=Warn 3=Error */
typedef void (*CK_LogCallback)(int level, const char* msg, void* userdata);

/** Watchdog timeout callback */
typedef void (*CK_WatchdogCallback)(const char* threadName, void* userdata);

/** MemoryMonitor warning callback */
typedef void (*CK_MemoryWarningCallback)(CK_MemorySnapshot snap, void* userdata);

/** NTP sync result callback: success 1=OK 0=fail */
typedef void (*CK_NTPSyncCallback)(int success, int64_t offsetMs, void* userdata);

/** Config hot-reload change callback */
typedef void (*CK_ConfigChangeCallback)(const char* section, const char* key,
                                        const char* value, void* userdata);

/** TCPServer: session handle is BORROWED — see CK_TCPSession_Retain */
typedef void (*CK_TCPConnectedCb)   (void* session, void* userdata);
typedef void (*CK_TCPDisconnectedCb)(void* session, void* userdata);
typedef void (*CK_TCPServerRecvCb)  (void* session, const uint8_t* data,
                                     size_t len, void* userdata);
typedef void (*CK_TCPClientRecvCb)  (const uint8_t* data, size_t len,
                                     void* userdata);
typedef void (*CK_UDPServerRecvCb)  (const uint8_t* data, size_t len,
                                     const char* fromIP, int fromPort,
                                     void* userdata);
typedef void (*CK_UDPClientRecvCb)  (const uint8_t* data, size_t len,
                                     const char* fromIP, int fromPort,
                                     void* userdata);
typedef void (*CK_ErrorCallback)    (const char* msg, void* userdata);
typedef void (*CK_TimerCallback)    (void* userdata);
typedef void (*CK_ProgressCallback) (uint64_t transferred, uint64_t total,
                                     void* userdata);


/* ================================================================
 * Error query (thread-local)
 * ================================================================ */

/** @return Last error string on this thread. Never NULL. */
COREKIT_C_API const char* CK_GetLastError();


/* ================================================================
 * Module IDs — string constants for CK_Library_Init / Enable / Disable
 * ================================================================ */

#define CK_MODULE_LOGGER        "Logger"
#define CK_MODULE_CONFIG        "Config"
#define CK_MODULE_NTP           "NTP"
#define CK_MODULE_SYSINFO       "SysInfo"
#define CK_MODULE_PROCESSINFO   "ProcessInfo"
#define CK_MODULE_PROCMANAGER   "ProcessManager"
#define CK_MODULE_CRASHDUMP     "CrashDump"
#define CK_MODULE_WATCHDOG      "Watchdog"
#define CK_MODULE_MEMMONITOR    "MemoryMonitor"
#define CK_MODULE_NETSTAT       "NetStat"
#define CK_MODULE_THREADPOOL    "ThreadPool"
#define CK_MODULE_TIMER         "Timer"


/* ----------------------------------------------------------------
 * CK_ModuleState — returned by CK_Library_GetAllStates()
 *   status: 0=Active  1=AutoEnabled  2=Inactive  3=Failed
 * ---------------------------------------------------------------- */
typedef struct {
    char module [64];
    int  status;          /* 0=Active 1=AutoEnabled 2=Inactive 3=Failed */
    char name   [64];
    char message[256];
} CK_ModuleState;


/* ================================================================
 * Library — singleton lifecycle & module management
 *
 * Usage (two-step):
 *  1. CK_Library_RegisterBuiltins()   — register all built-in factories (call once)
 *  2. CK_Library_Init(modules, n)     — init selected modules with dep-resolution
 *  3. use CK_Library_Get*() to borrow managed module handles (no Destroy needed)
 *  4. CK_Library_Shutdown()           — shutdown all modules at program exit
 *
 * Alternatively, use CK_Create*()/CK_*_Destroy() for standalone instances
 * that are completely independent of the singleton.
 * ================================================================ */

/** Register all built-in module factories with the CoreKit singleton.
 *  Must be called before CK_Library_Init(). Safe to call multiple times. */
COREKIT_C_API void CK_Library_RegisterBuiltins();

/** Initialize the CoreKit singleton with the given module IDs.
 *  Dependencies are resolved and auto-enabled automatically.
 *  @param modules  NULL-terminated array of CK_MODULE_* strings
 *  @param count    number of entries in @p modules */
COREKIT_C_API void CK_Library_Init    (const char* modules[], int count);

/** Shutdown the CoreKit singleton and all managed modules. */
COREKIT_C_API void CK_Library_Shutdown();

/** Enable a single module at runtime (with auto-dependency resolution). */
COREKIT_C_API void CK_Library_Enable  (const char* module);

/** Disable a single module and free its resources. */
COREKIT_C_API void CK_Library_Disable (const char* module);

/** @return 1 if the module is currently active, 0 otherwise. */
COREKIT_C_API int  CK_Library_IsEnabled(const char* module);

/** Fill @p buf with CK_ModuleState entries.
 *  @return number of entries written. */
COREKIT_C_API int  CK_Library_GetAllStates(CK_ModuleState* buf, int max);

/* Borrow managed module handles from the singleton.
 * The returned pointer is valid until CK_Library_Disable() or CK_Library_Shutdown().
 * Do NOT call CK_*_Destroy() on these handles — the singleton owns them. */
COREKIT_C_API void* CK_Library_GetLogger();
COREKIT_C_API void* CK_Library_GetConfig();
COREKIT_C_API void* CK_Library_GetNTP();
COREKIT_C_API void* CK_Library_GetSysInfo();
COREKIT_C_API void* CK_Library_GetProcessInfo();
COREKIT_C_API void* CK_Library_GetProcessManager();
COREKIT_C_API void* CK_Library_GetCrashDump();
COREKIT_C_API void* CK_Library_GetWatchdog();
COREKIT_C_API void* CK_Library_GetMemoryMonitor();
COREKIT_C_API void* CK_Library_GetNetStat();
COREKIT_C_API void* CK_Library_GetThreadPool();
COREKIT_C_API void* CK_Library_GetTimer();



/* ================================================================
 * Logger
 * ================================================================ */

/** @return Opaque Logger handle. Must be freed with CK_Logger_Destroy. */
COREKIT_C_API void*    CK_CreateLogger();
COREKIT_C_API void     CK_Logger_SetPath         (void* h, const char* path);
COREKIT_C_API void     CK_Logger_SetMinLevel      (void* h, int level);
/** @param cap 0 = unlimited */
COREKIT_C_API void     CK_Logger_SetQueueCapacity (void* h, uint32_t cap);
/** @param policy 0=Block, 1=Drop (default 0) */
COREKIT_C_API void     CK_Logger_SetDropPolicy    (void* h, int policy);
COREKIT_C_API void     CK_Logger_SetOnLog         (void* h, CK_LogCallback cb, void* userdata);
COREKIT_C_API void     CK_Logger_Debug            (void* h, const char* msg);
COREKIT_C_API void     CK_Logger_Info             (void* h, const char* msg);
COREKIT_C_API void     CK_Logger_Warn             (void* h, const char* msg);
COREKIT_C_API void     CK_Logger_Error            (void* h, const char* msg);
COREKIT_C_API void     CK_Logger_Flush            (void* h);
COREKIT_C_API uint64_t CK_Logger_GetDropCount     (void* h);
COREKIT_C_API void     CK_Logger_Destroy          (void* h);


/* ================================================================
 * Config
 * ================================================================ */

/** @return Opaque Config handle. Must be freed with CK_Config_Destroy. */
COREKIT_C_API void*       CK_CreateConfig();
/** @param format 0=INI, 1=JSON  @return 0=OK -1=fail */
COREKIT_C_API int         CK_Config_Load          (void* h, const char* path, int format);
COREKIT_C_API const char* CK_Config_GetString     (void* h, const char* section,
                                                    const char* key, const char* defaultVal);
COREKIT_C_API int         CK_Config_GetInt        (void* h, const char* section,
                                                    const char* key, int defaultVal);
COREKIT_C_API double      CK_Config_GetDouble     (void* h, const char* section,
                                                    const char* key, double defaultVal);
COREKIT_C_API int         CK_Config_GetBool       (void* h, const char* section,
                                                    const char* key, int defaultVal);
COREKIT_C_API void        CK_Config_Set           (void* h, const char* section,
                                                    const char* key, const char* value);
/** @return 0=OK -1=fail */
COREKIT_C_API int         CK_Config_Save          (void* h, const char* path);
/** @param enable 1=ON 0=OFF */
COREKIT_C_API void        CK_Config_EnableWatcher (void* h, int enable);
COREKIT_C_API void        CK_Config_SetOnChange   (void* h, CK_ConfigChangeCallback cb,
                                                    void* userdata);
COREKIT_C_API void        CK_Config_Destroy       (void* h);


/* ================================================================
 * NTP
 * ================================================================ */

/** @return Opaque NTP handle. Must be freed with CK_NTP_Destroy. */
COREKIT_C_API void*       CK_CreateNTP();
COREKIT_C_API void        CK_NTP_SetServer        (void* h, const char* host, int port);
COREKIT_C_API void        CK_NTP_SetSyncInterval  (void* h, uint32_t intervalMs);
COREKIT_C_API void        CK_NTP_SetMaxOffset     (void* h, int64_t maxMs);
COREKIT_C_API void        CK_NTP_SetOnSync        (void* h, CK_NTPSyncCallback cb,
                                                    void* userdata);
/** @return 0=OK -1=fail */
COREKIT_C_API int         CK_NTP_Sync             (void* h);
COREKIT_C_API int64_t     CK_NTP_GetOffsetMs      (void* h);
/** @return 1=synced 0=not synced */
COREKIT_C_API int         CK_NTP_IsSynced         (void* h);
/** @return Last KoD code string, or "" if none */
COREKIT_C_API const char* CK_NTP_GetLastKissCode  (void* h);
COREKIT_C_API void        CK_NTP_Destroy          (void* h);


/* ================================================================
 * SysInfo
 * ================================================================ */

/** @return Opaque SysInfo handle. Must be freed with CK_SysInfo_Destroy. */
COREKIT_C_API void*       CK_CreateSysInfo();
/** @brief Fills all fields at once — more efficient than individual getters. */
COREKIT_C_API void        CK_SysInfo_GetSnapshot      (void* h, CK_SystemInfo* out);
COREKIT_C_API const char* CK_SysInfo_GetOSVersion     (void* h);
COREKIT_C_API const char* CK_SysInfo_GetOSBuild       (void* h);
COREKIT_C_API const char* CK_SysInfo_GetCPUName       (void* h);
COREKIT_C_API uint32_t    CK_SysInfo_GetCPUCores      (void* h);
COREKIT_C_API uint64_t    CK_SysInfo_GetTotalMemory   (void* h);
COREKIT_C_API const char* CK_SysInfo_GetExecutablePath(void* h);
COREKIT_C_API const char* CK_SysInfo_GetExecutableName(void* h);
COREKIT_C_API void        CK_SysInfo_Destroy          (void* h);


/* ================================================================
 * ProcessManager
 * ================================================================ */

/** @return Opaque ProcessManager handle. */
COREKIT_C_API void*  CK_CreateProcessManager();
/** @return 0=OK -1=fail */
COREKIT_C_API int    CK_ProcessManager_Terminate (void* h, uint32_t pid);
COREKIT_C_API int    CK_ProcessManager_Suspend   (void* h, uint32_t pid);
COREKIT_C_API int    CK_ProcessManager_Resume    (void* h, uint32_t pid);
/**
 * @param priority 0=Idle 1=BelowNormal 2=Normal 3=AboveNormal 4=High 5=RealTime
 * @return 0=OK -1=fail
 */
COREKIT_C_API int    CK_ProcessManager_SetPriority(void* h, uint32_t pid, int priority);
COREKIT_C_API void   CK_ProcessManager_Destroy   (void* h);


/* ================================================================
 * ProcessInfo
 * ================================================================ */

/** @return Opaque ProcessInfo handle. */
COREKIT_C_API void*  CK_CreateProcessInfo();
COREKIT_C_API void   CK_ProcessInfo_GetSnapshot (void* h, CK_ProcessSnapshot* out);
COREKIT_C_API void   CK_ProcessInfo_Destroy     (void* h);


/* ================================================================
 * CrashDump
 * ================================================================ */

/** @return Opaque CrashDump handle. Registers global exception handlers on Init. */
COREKIT_C_API void*  CK_CreateCrashDump();
COREKIT_C_API void   CK_CrashDump_SetDumpPath  (void* h, const char* path);
/** @param filePath nullptr = auto-generated path  @return 0=OK -1=fail */
COREKIT_C_API int    CK_CrashDump_CreateDump   (void* h, const char* filePath);
COREKIT_C_API void   CK_CrashDump_Destroy      (void* h);


/* ================================================================
 * Watchdog
 * ================================================================ */

/** @return Opaque Watchdog handle. */
COREKIT_C_API void*  CK_CreateWatchdog();
COREKIT_C_API void   CK_Watchdog_RegisterThread  (void* h, const char* name,
                                                   uint32_t timeoutMs);
COREKIT_C_API void   CK_Watchdog_UnregisterThread(void* h, const char* name);
COREKIT_C_API void   CK_Watchdog_Heartbeat       (void* h, const char* name);
COREKIT_C_API void   CK_Watchdog_SetOnTimeout    (void* h, CK_WatchdogCallback cb,
                                                   void* userdata);
COREKIT_C_API void   CK_Watchdog_Destroy         (void* h);


/* ================================================================
 * MemoryMonitor
 * ================================================================ */

/** @return Opaque MemoryMonitor handle. */
COREKIT_C_API void*  CK_CreateMemoryMonitor();
COREKIT_C_API void   CK_MemoryMonitor_GetSnapshot       (void* h, CK_MemorySnapshot* out);
/** @return 1=leaking 0=not leaking */
COREKIT_C_API int    CK_MemoryMonitor_IsLeaking         (void* h, uint32_t windowSec,
                                                          uint64_t growthBytes);
COREKIT_C_API void   CK_MemoryMonitor_SetCheckInterval  (void* h, uint32_t ms);
COREKIT_C_API void   CK_MemoryMonitor_SetWarningThreshold(void* h, uint64_t bytes);
COREKIT_C_API void   CK_MemoryMonitor_SetOnWarning      (void* h,
                                                          CK_MemoryWarningCallback cb,
                                                          void* userdata);
COREKIT_C_API void   CK_MemoryMonitor_Destroy           (void* h);


/* ================================================================
 * MemoryPool  (single-size pool)
 * ================================================================ */

/**
 * @return Opaque MemoryPool handle.
 * @param bufferSize  Size of each buffer slot.
 * @param initialCapacity  Pre-allocated slot count.
 */
COREKIT_C_API void*    CK_CreateMemoryPool       (size_t bufferSize, size_t initialCapacity);
/** @return Opaque BufHandle. Release with CK_BufHandle_Release. */
COREKIT_C_API void*    CK_MemoryPool_Acquire     (void* h);
COREKIT_C_API size_t   CK_MemoryPool_GetAvailable(void* h);
COREKIT_C_API size_t   CK_MemoryPool_GetCapacity (void* h);
COREKIT_C_API void     CK_MemoryPool_Destroy     (void* h);

/** @brief Opaque buffer handle operations (shared across MemoryPool & SlabPool) */
COREKIT_C_API uint8_t* CK_BufHandle_Data   (void* buf);
COREKIT_C_API size_t   CK_BufHandle_Size   (void* buf);
COREKIT_C_API void     CK_BufHandle_Release(void* buf);


/* ================================================================
 * SlabPool  (multi-bucket pool)
 * ================================================================ */

/**
 * @return Opaque SlabPool handle.
 * @param bucketSizes  Array of bucket sizes.
 * @param count        Number of elements in bucketSizes.
 * @param bucketsPerSlab  Pre-allocated count per bucket (0 = default 64).
 */
COREKIT_C_API void*  CK_CreateSlabPool   (const size_t* bucketSizes, int count,
                                           size_t bucketsPerSlab);
/** @return Opaque BufHandle. Release with CK_BufHandle_Release. */
COREKIT_C_API void*  CK_SlabPool_Acquire (void* h, size_t requestedSize);
COREKIT_C_API size_t CK_SlabPool_GetBucketCount(void* h);
COREKIT_C_API void   CK_SlabPool_Destroy (void* h);


/* ================================================================
 * NetStat
 * ================================================================ */

/** @return Opaque NetStat handle. */
COREKIT_C_API void*  CK_CreateNetStat();
/**
 * @brief Fills buf with up to maxCount connections.
 * @return Number of connections filled, or -1 on error.
 */
COREKIT_C_API int    CK_NetStat_GetConnections(void* h, CK_NetConnection* buf,
                                                int maxCount);
COREKIT_C_API void   CK_NetStat_Destroy      (void* h);


/* ================================================================
 * TimeUtil  (stateless utilities — no handle required)
 * ================================================================ */

/** Current local time; format = strftime pattern (nullptr = "%Y-%m-%d %H:%M:%S") */
COREKIT_C_API const char* CK_TimeUtil_NowFormatted    (const char* format);
/** "2026-04-02 15:30:00.123" */
COREKIT_C_API const char* CK_TimeUtil_NowForLog       ();
/** "20260402_153000" */
COREKIT_C_API const char* CK_TimeUtil_NowForFileName  ();
/** Convert Unix timestamp to string (format = nullptr => default) */
COREKIT_C_API const char* CK_TimeUtil_TimestampToString(uint64_t timestamp,
                                                         const char* format);
/** Convert string to Unix timestamp */
COREKIT_C_API uint64_t    CK_TimeUtil_StringToTimestamp(const char* timeStr,
                                                         const char* format);
/** High-precision monotonic milliseconds (for intervals, not epoch) */
COREKIT_C_API uint64_t    CK_TimeUtil_NowMilliseconds ();
/** High-precision monotonic microseconds */
COREKIT_C_API uint64_t    CK_TimeUtil_NowMicroseconds ();
/** Unix epoch in milliseconds */
COREKIT_C_API uint64_t    CK_TimeUtil_EpochMilliseconds();


/* ================================================================
 * ThreadPool
 * ================================================================ */

/** @return Opaque ThreadPool handle. Default worker count = CPU core count. */
COREKIT_C_API void*    CK_CreateThreadPool();
COREKIT_C_API void     CK_ThreadPool_SetThreadCount (void* h, uint32_t count);
/**
 * @brief Posts a fire-and-forget task.
 * @param fn   C function pointer to execute on a pool thread.
 * @param arg  Passed as the first argument to fn.
 */
COREKIT_C_API void     CK_ThreadPool_Post           (void* h, void (*fn)(void*),
                                                      void* arg);
COREKIT_C_API uint32_t CK_ThreadPool_GetThreadCount (void* h);
COREKIT_C_API uint32_t CK_ThreadPool_GetPendingCount(void* h);
COREKIT_C_API void     CK_ThreadPool_Destroy        (void* h);


/* ================================================================
 * Timer
 * ================================================================ */

/** @return Opaque Timer handle. */
COREKIT_C_API void*    CK_CreateTimer();
/**
 * @brief Schedules a recurring callback.
 * @return TimerID (non-zero) or 0 on failure.
 */
COREKIT_C_API uint32_t CK_Timer_Schedule    (void* h, const char* name,
                                              uint32_t intervalMs,
                                              CK_TimerCallback cb, void* userdata);
/**
 * @brief Schedules a one-shot callback after delayMs.
 * @return TimerID (non-zero) or 0 on failure.
 */
COREKIT_C_API uint32_t CK_Timer_ScheduleOnce(void* h, const char* name,
                                              uint32_t delayMs,
                                              CK_TimerCallback cb, void* userdata);
COREKIT_C_API void     CK_Timer_Cancel     (void* h, uint32_t id);
COREKIT_C_API void     CK_Timer_CancelAll  (void* h);
COREKIT_C_API void     CK_Timer_Destroy    (void* h);


/* ================================================================
 * TCPServer
 * ================================================================ */

/** @return Opaque TCPServer handle. */
COREKIT_C_API void*  CK_CreateTCPServer();
/** @return 0=OK -1=fail */
COREKIT_C_API int    CK_TCPServer_Listen          (void* h, int port, int backlog);
COREKIT_C_API void   CK_TCPServer_Stop            (void* h);
/** @param mode 0=Plain 1=TLS */
COREKIT_C_API void   CK_TCPServer_SetSecurityMode (void* h, int mode);
/** @return 0=OK -1=fail */
COREKIT_C_API int    CK_TCPServer_SetCertificate  (void* h, const char* certPath,
                                                    const char* keyPath);
COREKIT_C_API void   CK_TCPServer_SetOnConnected  (void* h, CK_TCPConnectedCb    cb,
                                                    void* userdata);
COREKIT_C_API void   CK_TCPServer_SetOnDisconnected(void* h, CK_TCPDisconnectedCb cb,
                                                     void* userdata);
COREKIT_C_API void   CK_TCPServer_SetOnReceived   (void* h, CK_TCPServerRecvCb   cb,
                                                    void* userdata);
COREKIT_C_API void   CK_TCPServer_SetOnError      (void* h, CK_ErrorCallback     cb,
                                                    void* userdata);
COREKIT_C_API int    CK_TCPServer_GetPort         (void* h);
/** @return 1=listening 0=not listening */
COREKIT_C_API int    CK_TCPServer_IsListening     (void* h);
COREKIT_C_API int    CK_TCPServer_GetSessionCount (void* h);
COREKIT_C_API void   CK_TCPServer_DisconnectAll   (void* h);
COREKIT_C_API void   CK_TCPServer_Destroy         (void* h);


/* ================================================================
 * TCPSession
 *
 * void* session pointers inside CK_TCP*Cb callbacks are BORROWED.
 * Safe to use within the callback only. Use CK_TCPSession_Retain
 * to extend the lifetime (must call CK_TCPSession_Release to free).
 * ================================================================ */

/** Creates a retained (ref-counted) copy. Call CK_TCPSession_Release when done. */
COREKIT_C_API void*       CK_TCPSession_Retain    (void* session);
COREKIT_C_API void        CK_TCPSession_Release   (void* retained);
/** @return 0=OK -1=fail */
COREKIT_C_API int         CK_TCPSession_Send      (void* session,
                                                    const uint8_t* data, size_t len);
COREKIT_C_API void        CK_TCPSession_Disconnect(void* session);
COREKIT_C_API const char* CK_TCPSession_GetRemoteIP  (void* session);
COREKIT_C_API int         CK_TCPSession_GetRemotePort(void* session);
COREKIT_C_API uint64_t    CK_TCPSession_GetSessionID (void* session);
/** @return 1=connected 0=not */
COREKIT_C_API int         CK_TCPSession_IsConnected  (void* session);


/* ================================================================
 * TCPClient
 * ================================================================ */

/** @return Opaque TCPClient handle. */
COREKIT_C_API void*       CK_CreateTCPClient();
/** @param mode 0=Sync 1=Async */
COREKIT_C_API void        CK_TCPClient_SetMode              (void* h, int mode);
/** @param mode 0=Plain 1=TLS */
COREKIT_C_API void        CK_TCPClient_SetSecurityMode      (void* h, int mode);
COREKIT_C_API void        CK_TCPClient_SetVerifyCertificate (void* h, int verify);
/** @return 0=OK -1=fail */
COREKIT_C_API int         CK_TCPClient_Connect    (void* h, const char* ip, int port);
COREKIT_C_API void        CK_TCPClient_Disconnect (void* h);
/** @return 1=connected 0=not */
COREKIT_C_API int         CK_TCPClient_IsConnected(void* h);
/** @return 0=OK -1=fail */
COREKIT_C_API int         CK_TCPClient_Send       (void* h, const uint8_t* data,
                                                    size_t len);
/**
 * @brief Synchronous receive (Sync mode only).
 * @param outLen  Set to number of bytes received on success.
 * @return 0=OK -1=fail
 */
COREKIT_C_API int         CK_TCPClient_Recv       (void* h, uint8_t* buf,
                                                    size_t bufSize, uint32_t timeoutMs,
                                                    size_t* outLen);
COREKIT_C_API void        CK_TCPClient_SetOnConnected   (void* h, void (*cb)(void*),
                                                          void* userdata);
COREKIT_C_API void        CK_TCPClient_SetOnDisconnected(void* h, void (*cb)(void*),
                                                          void* userdata);
COREKIT_C_API void        CK_TCPClient_SetOnReceived    (void* h,
                                                          CK_TCPClientRecvCb cb,
                                                          void* userdata);
COREKIT_C_API void        CK_TCPClient_SetOnError       (void* h,
                                                          CK_ErrorCallback cb,
                                                          void* userdata);
COREKIT_C_API const char* CK_TCPClient_GetRemoteIP  (void* h);
COREKIT_C_API int         CK_TCPClient_GetRemotePort (void* h);
COREKIT_C_API void        CK_TCPClient_Destroy       (void* h);


/* ================================================================
 * UDPServer
 * ================================================================ */

/** @return Opaque UDPServer handle. */
COREKIT_C_API void*  CK_CreateUDPServer();
/** @param mode 0=Sync 1=Async */
COREKIT_C_API void   CK_UDPServer_SetMode           (void* h, int mode);
/** @param mode 0=Plain 1=TLS(DTLS) */
COREKIT_C_API void   CK_UDPServer_SetSecurityMode   (void* h, int mode);
/** @return 0=OK -1=fail */
COREKIT_C_API int    CK_UDPServer_SetCertificate    (void* h, const char* certPath,
                                                      const char* keyPath);
/** @return 0=OK -1=fail */
COREKIT_C_API int    CK_UDPServer_Bind              (void* h, int port);
COREKIT_C_API void   CK_UDPServer_Stop              (void* h);
/** @return 0=OK -1=fail */
COREKIT_C_API int    CK_UDPServer_SendTo            (void* h, const char* ip, int port,
                                                      const uint8_t* data, size_t len);
/**
 * @brief Synchronous receive (Sync mode only).
 * @param fromIP      Caller-allocated buffer for remote IP string.
 * @param fromIPSize  Size of fromIP buffer.
 * @param fromPort    Output remote port.
 * @param outLen      Output received byte count.
 * @return 0=OK -1=fail
 */
COREKIT_C_API int    CK_UDPServer_RecvFrom          (void* h, uint8_t* buf,
                                                      size_t bufSize, uint32_t timeoutMs,
                                                      char* fromIP, int fromIPSize,
                                                      int* fromPort, size_t* outLen);
COREKIT_C_API void   CK_UDPServer_SetOnReceived     (void* h, CK_UDPServerRecvCb cb,
                                                      void* userdata);
COREKIT_C_API void   CK_UDPServer_SetOnError        (void* h, CK_ErrorCallback    cb,
                                                      void* userdata);
COREKIT_C_API int    CK_UDPServer_GetPort           (void* h);
/** @return 1=bound 0=not bound */
COREKIT_C_API int    CK_UDPServer_IsBound           (void* h);
COREKIT_C_API void   CK_UDPServer_Destroy           (void* h);


/* ================================================================
 * UDPClient
 * ================================================================ */

/** @return Opaque UDPClient handle. */
COREKIT_C_API void*  CK_CreateUDPClient();
/** @param mode 0=Sync 1=Async */
COREKIT_C_API void   CK_UDPClient_SetMode             (void* h, int mode);
/** @param mode 0=Plain 1=TLS(DTLS) */
COREKIT_C_API void   CK_UDPClient_SetSecurityMode     (void* h, int mode);
COREKIT_C_API void   CK_UDPClient_SetVerifyCertificate(void* h, int verify);
/** @return 0=OK -1=fail */
COREKIT_C_API int    CK_UDPClient_SendTo              (void* h, const char* ip, int port,
                                                        const uint8_t* data, size_t len);
/**
 * @brief Synchronous receive.
 * @param fromIP      Caller-allocated buffer for remote IP.
 * @param fromIPSize  Size of fromIP buffer.
 * @return 0=OK -1=fail
 */
COREKIT_C_API int    CK_UDPClient_RecvFrom            (void* h, uint8_t* buf,
                                                        size_t bufSize, uint32_t timeoutMs,
                                                        char* fromIP, int fromIPSize,
                                                        int* fromPort, size_t* outLen);
/** @return 0=OK -1=fail */
COREKIT_C_API int    CK_UDPClient_BindLocal           (void* h, int localPort);
COREKIT_C_API void   CK_UDPClient_SetOnReceived       (void* h, CK_UDPClientRecvCb cb,
                                                        void* userdata);
COREKIT_C_API void   CK_UDPClient_SetOnError          (void* h, CK_ErrorCallback    cb,
                                                        void* userdata);
COREKIT_C_API void   CK_UDPClient_Destroy             (void* h);


/* ================================================================
 * FTPClient
 * ================================================================ */

/** @return Opaque FTPClient handle. */
COREKIT_C_API void*  CK_CreateFTPClient();
/** @return 0=OK -1=fail */
COREKIT_C_API int    CK_FTPClient_Connect       (void* h, const char* host, int port,
                                                  const char* user, const char* password);
COREKIT_C_API void   CK_FTPClient_Disconnect    (void* h);
/** @return 1=connected 0=not */
COREKIT_C_API int    CK_FTPClient_IsConnected   (void* h);
/** @return 0=OK -1=fail */
COREKIT_C_API int    CK_FTPClient_Upload        (void* h, const char* localPath,
                                                  const char* remotePath);
/** @return 0=OK -1=fail */
COREKIT_C_API int    CK_FTPClient_Download      (void* h, const char* remotePath,
                                                  const char* localPath);
/**
 * @brief Lists a remote directory.
 * @return Number of entries filled (may be less than maxCount), or -1 on error.
 */
COREKIT_C_API int    CK_FTPClient_ListDirectory (void* h, const char* remotePath,
                                                  CK_FileInfo* buf, int maxCount);
/** @return 0=OK -1=fail */
COREKIT_C_API int    CK_FTPClient_GetFileInfo   (void* h, const char* remotePath,
                                                  CK_FileInfo* out);
/** @param passive 1=PASV (default) 0=PORT */
COREKIT_C_API void   CK_FTPClient_SetPassiveMode(void* h, int passive);
COREKIT_C_API void   CK_FTPClient_SetProgressCallback(void* h, CK_ProgressCallback cb,
                                                       void* userdata);
COREKIT_C_API void   CK_FTPClient_Destroy       (void* h);


/* ================================================================
 * SFTPClient
 * ================================================================ */

/** @return Opaque SFTPClient handle. */
COREKIT_C_API void*  CK_CreateSFTPClient();
/** @return 0=OK -1=fail */
COREKIT_C_API int    CK_SFTPClient_Connect         (void* h, const char* host, int port,
                                                     const char* user,
                                                     const char* password);
/**
 * @brief Connects using SSH private key.
 * @param passphrase  Passphrase for the private key (nullptr or "" = none).
 * @return 0=OK -1=fail
 */
COREKIT_C_API int    CK_SFTPClient_ConnectWithKey  (void* h, const char* host, int port,
                                                     const char* user,
                                                     const char* privateKeyPath,
                                                     const char* passphrase);
COREKIT_C_API void   CK_SFTPClient_Disconnect      (void* h);
/** @return 1=connected 0=not */
COREKIT_C_API int    CK_SFTPClient_IsConnected     (void* h);
/** @return 0=OK -1=fail */
COREKIT_C_API int    CK_SFTPClient_Upload          (void* h, const char* localPath,
                                                     const char* remotePath);
/** @return 0=OK -1=fail */
COREKIT_C_API int    CK_SFTPClient_Download        (void* h, const char* remotePath,
                                                     const char* localPath);
/**
 * @brief Lists a remote directory.
 * @return Number of entries filled, or -1 on error.
 */
COREKIT_C_API int    CK_SFTPClient_ListDirectory   (void* h, const char* remotePath,
                                                     CK_FileInfo* buf, int maxCount);
/** @return 0=OK -1=fail */
COREKIT_C_API int    CK_SFTPClient_GetFileInfo     (void* h, const char* remotePath,
                                                     CK_FileInfo* out);
COREKIT_C_API void   CK_SFTPClient_SetProgressCallback(void* h, CK_ProgressCallback cb,
                                                        void* userdata);
COREKIT_C_API void   CK_SFTPClient_Destroy         (void* h);


/* ================================================================
 * HTTPClient
 * ================================================================ */

/**
 * @brief HTTP 응답 콜백.
 *
 * 동기 요청 완료 시 또는 비동기 요청 완료 시 호출됩니다.
 * @param statusCode  HTTP 상태 코드 (오류 시 0)
 * @param body        응답 바디 (NUL-terminated, 유효 범위는 콜백 호출 시간 동안만)
 * @param bodySize    바이트 수
 * @param userdata    사용자 지정 포인터
 */
typedef void (*CK_HTTPResponseCallback)(int statusCode,
                                        const char* body, size_t bodySize,
                                        void* userdata);

/** @return Opaque HTTPClient handle. */
COREKIT_C_API void*  CK_CreateHTTPClient();
/** @return HTTP 상태 코드 (≥1), 연결 오류 시 -1 */
COREKIT_C_API int    CK_HTTPClient_Get   (void* h, const char* url,
                                          CK_HTTPResponseCallback cb, void* userdata);
/** @return HTTP 상태 코드, 연결 오류 시 -1 */
COREKIT_C_API int    CK_HTTPClient_Post  (void* h, const char* url, const char* body,
                                          CK_HTTPResponseCallback cb, void* userdata);
/** @return HTTP 상태 코드, 연결 오류 시 -1 */
COREKIT_C_API int    CK_HTTPClient_Put   (void* h, const char* url, const char* body,
                                          CK_HTTPResponseCallback cb, void* userdata);
/** @return HTTP 상태 코드, 연결 오류 시 -1 */
COREKIT_C_API int    CK_HTTPClient_Delete(void* h, const char* url,
                                          CK_HTTPResponseCallback cb, void* userdata);
/** @return HTTP 상태 코드, 연결 오류 시 -1 */
COREKIT_C_API int    CK_HTTPClient_Patch (void* h, const char* url, const char* body,
                                          CK_HTTPResponseCallback cb, void* userdata);
COREKIT_C_API void   CK_HTTPClient_SetTimeout       (void* h, uint32_t ms);
COREKIT_C_API void   CK_HTTPClient_SetConnectTimeout(void* h, uint32_t ms);
COREKIT_C_API void   CK_HTTPClient_SetVerifyCert    (void* h, int verify);
COREKIT_C_API void   CK_HTTPClient_SetUserAgent     (void* h, const char* ua);
COREKIT_C_API void   CK_HTTPClient_SetDefaultHeader (void* h, const char* key,
                                                      const char* value);
COREKIT_C_API void   CK_HTTPClient_SetFollowRedirects(void* h, int follow);
COREKIT_C_API void   CK_HTTPClient_SetMaxRedirects  (void* h, int max);
COREKIT_C_API void   CK_HTTPClient_Destroy          (void* h);


/* ================================================================
 * IPCServer
 * ================================================================ */

/** Callback invoked when data is received from the IPC client. */
typedef void (*CK_IPCRecvCallback)(const uint8_t* data, size_t size, void* userdata);

/** @return Opaque IPCServer handle. */
COREKIT_C_API void*  CK_CreateIPCServer();
/** @return 0=OK -1=fail (call CK_GetLastError() for reason) */
COREKIT_C_API int    CK_IPCServer_Listen    (void* h, const char* name);
COREKIT_C_API void   CK_IPCServer_Close     (void* h);
/** @return 1=listening 0=not */
COREKIT_C_API int    CK_IPCServer_IsListening(void* h);
/** @return 0=OK -1=fail */
COREKIT_C_API int    CK_IPCServer_Send      (void* h, const uint8_t* data, size_t size);
COREKIT_C_API void   CK_IPCServer_SetOnReceived         (void* h, CK_IPCRecvCallback cb,
                                                          void* userdata);
COREKIT_C_API void   CK_IPCServer_SetOnClientConnected  (void* h, void (*cb)(void* userdata),
                                                          void* userdata);
COREKIT_C_API void   CK_IPCServer_SetOnClientDisconnected(void* h, void (*cb)(void* userdata),
                                                           void* userdata);
COREKIT_C_API void   CK_IPCServer_Destroy   (void* h);


/* ================================================================
 * IPCClient
 * ================================================================ */

/** @return Opaque IPCClient handle. */
COREKIT_C_API void*  CK_CreateIPCClient();
/** @return 0=OK -1=fail */
COREKIT_C_API int    CK_IPCClient_Connect   (void* h, const char* name);
COREKIT_C_API void   CK_IPCClient_Disconnect(void* h);
/** @return 1=connected 0=not */
COREKIT_C_API int    CK_IPCClient_IsConnected(void* h);
/** @return 0=OK -1=fail */
COREKIT_C_API int    CK_IPCClient_Send      (void* h, const uint8_t* data, size_t size);
COREKIT_C_API void   CK_IPCClient_SetOnReceived   (void* h, CK_IPCRecvCallback cb,
                                                    void* userdata);
COREKIT_C_API void   CK_IPCClient_SetOnDisconnected(void* h, void (*cb)(void* userdata),
                                                     void* userdata);
COREKIT_C_API void   CK_IPCClient_Destroy   (void* h);


#ifdef __cplusplus
} /* extern "C" */
#endif
