"""
CoreKit C-ABI Python 테스트 클라이언트
======================================
ctypes를 사용하여 CoreKit.dll의 C-ABI 함수들을 검증합니다.

실행 방법:
    python test_corekit_c_api.py [CoreKit.dll 경로]
기본 경로: Build\\Release\\CoreKit.dll
"""

import ctypes
import sys
import os
import time
import threading

# ── DLL 로드 ──────────────────────────────────────────────────────────
DLL_PATH = sys.argv[1] if len(sys.argv) > 1 else r"Build\Release\CoreKit.dll"

if not os.path.exists(DLL_PATH):
    print(f"[ERROR] DLL not found: {DLL_PATH}")
    sys.exit(1)

ck = ctypes.CDLL(DLL_PATH)
print(f"[OK] Loaded: {DLL_PATH}")


# ── C 구조체 정의 ─────────────────────────────────────────────────────
class CK_SystemInfo(ctypes.Structure):
    _fields_ = [
        ("osVersion",      ctypes.c_char * 256),
        ("osBuild",        ctypes.c_char * 256),
        ("cpuName",        ctypes.c_char * 256),
        ("cpuCores",       ctypes.c_uint32),
        ("totalMemoryBytes", ctypes.c_uint64),
        ("executablePath", ctypes.c_char * 512),
        ("executableName", ctypes.c_char * 256),
    ]


class CK_ProcessSnapshot(ctypes.Structure):
    _fields_ = [
        ("pid",             ctypes.c_uint32),
        ("uptimeSeconds",   ctypes.c_uint64),
        ("memoryBytes",     ctypes.c_uint64),
        ("cpuUsagePercent", ctypes.c_double),
    ]


class CK_MemorySnapshot(ctypes.Structure):
    _fields_ = [
        ("workingSetBytes",     ctypes.c_uint64),
        ("privateUsageBytes",   ctypes.c_uint64),
        ("peakWorkingSetBytes", ctypes.c_uint64),
        ("virtualMemoryBytes",  ctypes.c_uint64),
        ("pageFaults",          ctypes.c_uint64),
    ]


class CK_NetConnection(ctypes.Structure):
    _fields_ = [
        ("protocol",   ctypes.c_int),
        ("localIP",    ctypes.c_char * 64),
        ("localPort",  ctypes.c_uint32),
        ("remoteIP",   ctypes.c_char * 64),
        ("remotePort", ctypes.c_uint32),
        ("state",      ctypes.c_int),
        ("owningPid",  ctypes.c_uint32),
    ]


# ── 콜백 타입 ─────────────────────────────────────────────────────────
LogCb = ctypes.CFUNCTYPE(None, ctypes.c_int, ctypes.c_char_p, ctypes.c_void_p)


# ── 함수 시그니처 설정 ────────────────────────────────────────────────
def sig(fn, restype, *argtypes):
    fn.restype  = restype
    fn.argtypes = list(argtypes)


sig(ck.CK_GetLastError,        ctypes.c_char_p)

# Logger
sig(ck.CK_CreateLogger,        ctypes.c_void_p)
sig(ck.CK_Logger_SetPath,      None, ctypes.c_void_p, ctypes.c_char_p)
sig(ck.CK_Logger_SetMinLevel,  None, ctypes.c_void_p, ctypes.c_int)
sig(ck.CK_Logger_SetOnLog,     None, ctypes.c_void_p, LogCb, ctypes.c_void_p)
sig(ck.CK_Logger_Debug,        None, ctypes.c_void_p, ctypes.c_char_p)
sig(ck.CK_Logger_Info,         None, ctypes.c_void_p, ctypes.c_char_p)
sig(ck.CK_Logger_Warn,         None, ctypes.c_void_p, ctypes.c_char_p)
sig(ck.CK_Logger_Error,        None, ctypes.c_void_p, ctypes.c_char_p)
sig(ck.CK_Logger_Flush,        None, ctypes.c_void_p)
sig(ck.CK_Logger_GetDropCount, ctypes.c_uint64, ctypes.c_void_p)
sig(ck.CK_Logger_Destroy,      None, ctypes.c_void_p)

# SysInfo
sig(ck.CK_CreateSysInfo,              ctypes.c_void_p)
sig(ck.CK_SysInfo_GetSnapshot,        None, ctypes.c_void_p, ctypes.POINTER(CK_SystemInfo))
sig(ck.CK_SysInfo_GetOSVersion,       ctypes.c_char_p, ctypes.c_void_p)
sig(ck.CK_SysInfo_GetCPUName,         ctypes.c_char_p, ctypes.c_void_p)
sig(ck.CK_SysInfo_GetCPUCores,        ctypes.c_uint32, ctypes.c_void_p)
sig(ck.CK_SysInfo_GetTotalMemory,     ctypes.c_uint64, ctypes.c_void_p)
sig(ck.CK_SysInfo_GetExecutablePath,  ctypes.c_char_p, ctypes.c_void_p)
sig(ck.CK_SysInfo_Destroy,            None, ctypes.c_void_p)

# ProcessInfo
sig(ck.CK_CreateProcessInfo,         ctypes.c_void_p)
sig(ck.CK_ProcessInfo_GetSnapshot,   None, ctypes.c_void_p, ctypes.POINTER(CK_ProcessSnapshot))
sig(ck.CK_ProcessInfo_Destroy,       None, ctypes.c_void_p)

# MemoryMonitor
sig(ck.CK_CreateMemoryMonitor,           ctypes.c_void_p)
sig(ck.CK_MemoryMonitor_GetSnapshot,     None, ctypes.c_void_p, ctypes.POINTER(CK_MemorySnapshot))
sig(ck.CK_MemoryMonitor_IsLeaking,       ctypes.c_int, ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint64)
sig(ck.CK_MemoryMonitor_Destroy,         None, ctypes.c_void_p)

# MemoryPool + BufHandle
sig(ck.CK_CreateMemoryPool,     ctypes.c_void_p, ctypes.c_size_t, ctypes.c_size_t)
sig(ck.CK_MemoryPool_Acquire,   ctypes.c_void_p, ctypes.c_void_p)
sig(ck.CK_MemoryPool_GetAvailable, ctypes.c_size_t, ctypes.c_void_p)
sig(ck.CK_MemoryPool_Destroy,   None, ctypes.c_void_p)
sig(ck.CK_BufHandle_Data,       ctypes.POINTER(ctypes.c_uint8), ctypes.c_void_p)
sig(ck.CK_BufHandle_Size,       ctypes.c_size_t, ctypes.c_void_p)
sig(ck.CK_BufHandle_Release,    None, ctypes.c_void_p)

# SlabPool
sig(ck.CK_CreateSlabPool,        ctypes.c_void_p,
    ctypes.POINTER(ctypes.c_size_t), ctypes.c_int, ctypes.c_size_t)
sig(ck.CK_SlabPool_Acquire,      ctypes.c_void_p, ctypes.c_void_p, ctypes.c_size_t)
sig(ck.CK_SlabPool_GetBucketCount, ctypes.c_size_t, ctypes.c_void_p)
sig(ck.CK_SlabPool_Destroy,      None, ctypes.c_void_p)

# NetStat
sig(ck.CK_CreateNetStat,           ctypes.c_void_p)
sig(ck.CK_NetStat_GetConnections,  ctypes.c_int,
    ctypes.c_void_p, ctypes.POINTER(CK_NetConnection), ctypes.c_int)
sig(ck.CK_NetStat_Destroy,         None, ctypes.c_void_p)

# TimeUtil
sig(ck.CK_TimeUtil_NowForLog,       ctypes.c_char_p)
sig(ck.CK_TimeUtil_NowForFileName,  ctypes.c_char_p)
sig(ck.CK_TimeUtil_NowMilliseconds, ctypes.c_uint64)
sig(ck.CK_TimeUtil_EpochMilliseconds, ctypes.c_uint64)

# ThreadPool
sig(ck.CK_CreateThreadPool,         ctypes.c_void_p)
sig(ck.CK_ThreadPool_SetThreadCount, None, ctypes.c_void_p, ctypes.c_uint32)
sig(ck.CK_ThreadPool_Post,           None, ctypes.c_void_p,
    ctypes.CFUNCTYPE(None, ctypes.c_void_p), ctypes.c_void_p)
sig(ck.CK_ThreadPool_GetThreadCount,  ctypes.c_uint32, ctypes.c_void_p)
sig(ck.CK_ThreadPool_GetPendingCount, ctypes.c_uint32, ctypes.c_void_p)
sig(ck.CK_ThreadPool_Destroy,         None, ctypes.c_void_p)

# Timer
sig(ck.CK_CreateTimer,       ctypes.c_void_p)
sig(ck.CK_Timer_ScheduleOnce, ctypes.c_uint32,
    ctypes.c_void_p, ctypes.c_char_p, ctypes.c_uint32,
    ctypes.CFUNCTYPE(None, ctypes.c_void_p), ctypes.c_void_p)
sig(ck.CK_Timer_CancelAll,   None, ctypes.c_void_p)
sig(ck.CK_Timer_Destroy,     None, ctypes.c_void_p)


# ── 테스트 유틸 ───────────────────────────────────────────────────────
PASS = 0
FAIL = 0

def ok(label):
    global PASS
    PASS += 1
    print(f"  [PASS] {label}")

def fail(label, reason=""):
    global FAIL
    FAIL += 1
    err = ck.CK_GetLastError()
    detail = reason or (err.decode() if err else "")
    print(f"  [FAIL] {label}  ← {detail}")


# ══════════════════════════════════════════════════════════════════════
print("\n=== Logger ===")
log_msgs = []
@LogCb
def on_log(level, msg, _):
    log_msgs.append((level, msg.decode()))

logger = ck.CK_CreateLogger()
if logger:   ok("CK_CreateLogger")
else:        fail("CK_CreateLogger")

ck.CK_Logger_SetMinLevel(logger, 0)  # Debug
ck.CK_Logger_SetOnLog(logger, on_log, None)
ck.CK_Logger_Debug(logger, b"debug msg")
ck.CK_Logger_Info(logger, b"info msg")
ck.CK_Logger_Warn(logger, b"warn msg")
ck.CK_Logger_Error(logger, b"error msg")
ck.CK_Logger_Flush(logger)
time.sleep(0.05)

drops = ck.CK_Logger_GetDropCount(logger)
ok(f"Logger: {len(log_msgs)} callbacks received, {drops} drops")
if len(log_msgs) >= 4: ok("Logger callbacks delivered")
else: fail("Logger callbacks", f"only {len(log_msgs)} received")

ck.CK_Logger_Destroy(logger)
ok("CK_Logger_Destroy")


# ══════════════════════════════════════════════════════════════════════
print("\n=== SysInfo ===")
si = ck.CK_CreateSysInfo()
if si:   ok("CK_CreateSysInfo")
else:    fail("CK_CreateSysInfo"); si = None

if si:
    snap = CK_SystemInfo()
    ck.CK_SysInfo_GetSnapshot(si, ctypes.byref(snap))
    os_ver = snap.osVersion.decode()
    cpu    = snap.cpuName.decode()
    cores  = snap.cpuCores
    mem_gb = snap.totalMemoryBytes / (1024**3)
    print(f"    OS:  {os_ver}")
    print(f"    CPU: {cpu} ({cores} cores)")
    print(f"    RAM: {mem_gb:.1f} GB")
    if os_ver: ok("SystemInfo populated")
    else:      fail("SystemInfo empty")
    ck.CK_SysInfo_Destroy(si)


# ══════════════════════════════════════════════════════════════════════
print("\n=== ProcessInfo ===")
pi = ck.CK_CreateProcessInfo()
if pi:   ok("CK_CreateProcessInfo")
else:    fail("CK_CreateProcessInfo"); pi = None

if pi:
    snap = CK_ProcessSnapshot()
    ck.CK_ProcessInfo_GetSnapshot(pi, ctypes.byref(snap))
    print(f"    PID: {snap.pid}  MEM: {snap.memoryBytes//1024//1024} MB  CPU: {snap.cpuUsagePercent:.1f}%")
    if snap.pid > 0: ok("ProcessSnapshot.pid valid")
    else:            fail("ProcessSnapshot.pid == 0")
    ck.CK_ProcessInfo_Destroy(pi)


# ══════════════════════════════════════════════════════════════════════
print("\n=== MemoryMonitor ===")
mm = ck.CK_CreateMemoryMonitor()
if mm:   ok("CK_CreateMemoryMonitor")
else:    fail("CK_CreateMemoryMonitor"); mm = None

if mm:
    snap = CK_MemorySnapshot()
    ck.CK_MemoryMonitor_GetSnapshot(mm, ctypes.byref(snap))
    ws_mb = snap.workingSetBytes // 1024 // 1024
    print(f"    WorkingSet: {ws_mb} MB  PageFaults: {snap.pageFaults}")
    if snap.workingSetBytes > 0: ok("MemorySnapshot populated")
    else:                        fail("MemorySnapshot empty")
    ck.CK_MemoryMonitor_Destroy(mm)


# ══════════════════════════════════════════════════════════════════════
print("\n=== MemoryPool ===")
pool = ck.CK_CreateMemoryPool(1024, 8)
if pool: ok("CK_CreateMemoryPool(1024, 8)")
else:    fail("CK_CreateMemoryPool"); pool = None

if pool:
    avail_before = ck.CK_MemoryPool_GetAvailable(pool)
    buf = ck.CK_MemoryPool_Acquire(pool)
    if buf:
        ok(f"CK_MemoryPool_Acquire  size={ck.CK_BufHandle_Size(buf)}")
        data_ptr = ck.CK_BufHandle_Data(buf)
        data_ptr[0] = 0xDE
        data_ptr[1] = 0xAD
        ok(f"BufHandle write ok: 0x{data_ptr[0]:02X} 0x{data_ptr[1]:02X}")
        ck.CK_BufHandle_Release(buf)
        ok("CK_BufHandle_Release")
    else:
        fail("CK_MemoryPool_Acquire")
    ck.CK_MemoryPool_Destroy(pool)


# ══════════════════════════════════════════════════════════════════════
print("\n=== SlabPool ===")
bucket_sizes = (ctypes.c_size_t * 4)(64, 256, 1024, 4096)
slab = ck.CK_CreateSlabPool(bucket_sizes, 4, 16)
if slab: ok(f"CK_CreateSlabPool  buckets={ck.CK_SlabPool_GetBucketCount(slab)}")
else:    fail("CK_CreateSlabPool"); slab = None

if slab:
    for req_sz in [32, 128, 512, 2048]:
        buf = ck.CK_SlabPool_Acquire(slab, req_sz)
        if buf:
            actual = ck.CK_BufHandle_Size(buf)
            ok(f"  Acquire({req_sz}) → buf size={actual}")
            ck.CK_BufHandle_Release(buf)
        else:
            fail(f"  Acquire({req_sz})")
    ck.CK_SlabPool_Destroy(slab)


# ══════════════════════════════════════════════════════════════════════
print("\n=== NetStat ===")
ns = ck.CK_CreateNetStat()
if ns:   ok("CK_CreateNetStat")
else:    fail("CK_CreateNetStat"); ns = None

if ns:
    buf = (CK_NetConnection * 512)()
    n = ck.CK_NetStat_GetConnections(ns, buf, 512)
    if n >= 0:
        ok(f"GetConnections returned {n} entries")
        for i in range(min(n, 3)):
            proto = "TCP" if buf[i].protocol == 0 else "UDP"
            print(f"    {proto}  {buf[i].localIP.decode()}:{buf[i].localPort}"
                  f"  →  {buf[i].remoteIP.decode()}:{buf[i].remotePort}"
                  f"  PID={buf[i].owningPid}")
    else:
        fail("GetConnections", ck.CK_GetLastError().decode())
    ck.CK_NetStat_Destroy(ns)


# ══════════════════════════════════════════════════════════════════════
print("\n=== TimeUtil ===")
now_log      = ck.CK_TimeUtil_NowForLog()
now_filename = ck.CK_TimeUtil_NowForFileName()
epoch_ms     = ck.CK_TimeUtil_EpochMilliseconds()
mono_ms      = ck.CK_TimeUtil_NowMilliseconds()
ok(f"NowForLog:      {now_log.decode()}")
ok(f"NowForFileName: {now_filename.decode()}")
ok(f"EpochMs:        {epoch_ms}")
ok(f"MonotonicMs:    {mono_ms}")


# ══════════════════════════════════════════════════════════════════════
print("\n=== ThreadPool ===")
tp = ck.CK_CreateThreadPool()
if tp:  ok("CK_CreateThreadPool")
else:   fail("CK_CreateThreadPool"); tp = None

if tp:
    ck.CK_ThreadPool_SetThreadCount(tp, 4)
    executed = threading.Event()
    TaskFn = ctypes.CFUNCTYPE(None, ctypes.c_void_p)

    @TaskFn
    def task(_):
        executed.set()

    ck.CK_ThreadPool_Post(tp, task, None)
    fired = executed.wait(timeout=2.0)
    if fired: ok("ThreadPool task executed")
    else:     fail("ThreadPool task timeout")
    ok(f"ThreadCount={ck.CK_ThreadPool_GetThreadCount(tp)}")
    ck.CK_ThreadPool_Destroy(tp)


# ══════════════════════════════════════════════════════════════════════
print("\n=== Timer ===")
timer = ck.CK_CreateTimer()
if timer: ok("CK_CreateTimer")
else:     fail("CK_CreateTimer"); timer = None

if timer:
    fired_ev = threading.Event()
    TimerFn = ctypes.CFUNCTYPE(None, ctypes.c_void_p)

    @TimerFn
    def on_timer(_):
        fired_ev.set()

    tid = ck.CK_Timer_ScheduleOnce(timer, b"test", 100, on_timer, None)
    if tid: ok(f"ScheduleOnce id={tid}")
    else:   fail("ScheduleOnce")
    fired = fired_ev.wait(timeout=2.0)
    if fired: ok("Timer callback fired within 2s")
    else:     fail("Timer callback timeout")
    ck.CK_Timer_Destroy(timer)


# ══════════════════════════════════════════════════════════════════════
print(f"\n{'='*50}")
total = PASS + FAIL
print(f"결과: {PASS}/{total} 통과  ({FAIL} 실패)\n")
sys.exit(0 if FAIL == 0 else 1)
