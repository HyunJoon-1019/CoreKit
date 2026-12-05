#pragma once
#include "../CoreKitTypes.h"
#include <cstddef>
#include <string>
#include <atomic>
#include <mutex>

namespace CoreKit
{
    /**
     * @brief 로그 큐가 가득 찼을 때의 처리 정책
     * - Discard : 새 로그를 버리고 드롭 카운터를 증가시킵니다 (기본값).
     * - Block   : 큐에 빈 공간이 생길 때까지 호출 스레드를 대기시킵니다.
     */
    enum class LogDropPolicy { Discard, Block };

    /**
     * @brief 로그 출력 포맷
     * - Text : "[2026-04-16 12:00:00.123] [INFO ] message" (기본값)
     * - Json : {"ts":"...","level":"INFO","msg":"...","key":"val"}
     */
    enum class LogFormat { Text, Json };

    class COREKIT_API Logger : public IModule
    {
    public:
        Logger();
        ~Logger();

        Result<void> Init()     override;
        void Shutdown() override;

        void Debug(const std::string& msg);
        void Info (const std::string& msg);
        void Warn (const std::string& msg);
        void Error(const std::string& msg);

        void SetLogPath    (const std::string& path);
        void SetMaxFileSize(size_t bytes);      // Rolling threshold (default: 10MB)
        void SetMaxFiles   (int count);         // Max rolling file count (default: 5)
        void SetMinLevel   (LogLevel level);    // Minimum log level (default: Debug)
        void SetOnLog      (LogCallback callback);

        // ── 출력 포맷 ──────────────────────────────────────────────────
        /// @brief 로그 출력 포맷을 설정합니다. (기본: Text)
        void SetFormat(LogFormat format);
        /// @brief JSON 포맷 사용 시 모든 로그 항목에 추가할 고정 필드를 설정합니다.
        /// @example logger.SetField("service", "auth-server");
        void SetField (const std::string& key, const std::string& value);
        /// @brief 설정된 고정 필드를 제거합니다.
        void RemoveField(const std::string& key);

        // ── 큐 용량 및 드롭 정책 ──────────────────────────────────────
        // maxEntries == 0 이면 무제한 (기본값)
        void SetQueueCapacity(size_t maxEntries);
        void SetDropPolicy   (LogDropPolicy policy);  // 기본: Discard

        // ── 배치 쓰기 제한 ─────────────────────────────────────────────
        // 워커 스레드가 한 번에 파일에 쓰는 최대 줄 수 (0 = 무제한, 기본값)
        // 큐가 폭발적으로 쌓여도 롤링 체크를 건너뛰지 않도록 제한합니다.
        void SetBatchSize(size_t maxLines);

        // 조회
        size_t GetQueueSize () const;   // 현재 큐 내 항목 수
        size_t GetDropCount () const;   // 누적 드롭된 로그 수

        // 플러시 제어 (CrashDump 패닉 시 호출용)
        static void FlushAll();
        void Flush();

    private:
        void         WriteLog     (LogLevel level, const std::string& msg);
        void         WorkerThread ();
        void         RollFile     (const std::string& logPath);
        std::string  FormatMessage(LogLevel level, const std::string& msg);

        std::string            m_logPath;
        std::atomic<size_t>    m_maxFileSize{ 10 * 1024 * 1024 };
        std::atomic<int>       m_maxFiles{ 5 };
        std::atomic<int>       m_minLevel{ static_cast<int>(LogLevel::Debug) };
        std::mutex             m_callbackMutex;
        LogCallback            m_callback;

        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };
}
