#pragma once
#include "../IModule.h"
#include <string>
#include <functional>
#include <cstdint>
#include <vector>
#include <memory>
#include <map>

namespace CoreKit
{
    /**
     * @brief Prometheus 레이블(태그) 타입.
     *
     * std::map을 사용하므로 키 순서가 항상 정렬됩니다.
     * 동일한 레이블 집합은 항상 동일한 직렬화 결과를 가집니다.
     *
     * @code
     * Labels l = {{"method", "GET"}, {"status", "200"}};
     * @endcode
     */
    using Labels = std::map<std::string, std::string>;

    /**
     * @brief 경량 Prometheus 호환 메트릭 수집기.
     *
     * Counter, Gauge, Histogram, Summary를 등록하고 Render()로
     * Prometheus 텍스트 포맷을 생성합니다.
     * StartServer()를 호출하면 지정 포트에서 HTTP 엔드포인트에 응답합니다.
     *   GET /metrics → Prometheus 텍스트
     *   GET /health  → {"status":"ok","checks":{"name":"ok"|"fail",...}}
     *
     * ── 레이블 없는 단순 사용 ──────────────────────────────────────────
     * @code
     * MetricsCollector mc;
     * mc.Init();
     *
     * auto req  = mc.RegisterCounter  ("http_requests_total", "Total requests");
     * auto mem  = mc.RegisterGauge    ("memory_bytes",        "Memory usage");
     * auto lat  = mc.RegisterHistogram("http_latency_seconds","Request latency",
     *                                  {0.005,0.01,0.025,0.05,0.1,0.5,1.0});
     *
     * req->Inc();
     * mem->Set(1024*1024);
     * lat->Observe(0.042);
     *
     * mc.RegisterHealthCheck("db", []{ return db.Ping().IsOK(); });
     * mc.StartServer(9090);
     * @endcode
     *
     * ── 레이블 기반 다차원 사용 ──────────────────────────────────────
     * @code
     * auto reqFamily = mc.RegisterCounterFamily("http_requests_total", "Total requests");
     * auto get200  = reqFamily->With({{"method","GET"},  {"status","200"}});
     * auto post404 = reqFamily->With({{"method","POST"}, {"status","404"}});
     *
     * get200->Inc();
     * post404->Inc();
     * @endcode
     */

    // ── Counter ────────────────────────────────────────────────────────────
    class COREKIT_API Counter
    {
    public:
        virtual ~Counter() = default;
        virtual void   Inc()         = 0;   ///< 1 증가
        virtual void   Add(double n) = 0;   ///< n 증가 (n >= 0)
        virtual double Value() const = 0;
        virtual void   Reset()       = 0;
    };

    // ── Gauge ──────────────────────────────────────────────────────────────
    class COREKIT_API Gauge
    {
    public:
        virtual ~Gauge() = default;
        virtual void   Set(double value)              = 0;
        virtual void   Inc(double delta = 1.0)        = 0;
        virtual void   Dec(double delta = 1.0)        = 0;
        virtual double Value()               const    = 0;
        virtual void   SetCollector(std::function<double()> fn) = 0;
    };

    // ── Histogram ─────────────────────────────────────────────────────────
    /**
     * @brief 버킷 기반 히스토그램.
     *
     * Observe(v) 호출 시 v 이하의 모든 버킷 카운터를 증가시킵니다.
     * Prometheus 텍스트 포맷:
     *   name_bucket{le="0.1"} 42
     *   name_bucket{le="+Inf"} 100
     *   name_sum 12.3
     *   name_count 100
     */
    class COREKIT_API Histogram
    {
    public:
        virtual ~Histogram() = default;
        virtual void     Observe(double value)    = 0;
        virtual double   Sum()             const  = 0;
        virtual uint64_t Count()           const  = 0;
        /// @brief le 이하의 누적 카운트 (le == +Inf 는 Count() 와 동일)
        virtual uint64_t BucketCount(double le) const = 0;
        virtual void     Reset()                = 0;
    };

    // ── Summary ───────────────────────────────────────────────────────────
    /**
     * @brief 슬라이딩 윈도우 기반 분위수 요약.
     *
     * 최근 windowSize 개의 관측값에서 분위수를 계산합니다.
     * Prometheus 텍스트 포맷:
     *   name{quantile="0.5"} 0.05
     *   name{quantile="0.9"} 0.1
     *   name{quantile="0.99"} 0.2
     *   name_sum 12.3
     *   name_count 100
     */
    class COREKIT_API Summary
    {
    public:
        virtual ~Summary() = default;
        virtual void     Observe(double value) = 0;
        virtual double   Sum()         const   = 0;
        virtual uint64_t Count()       const   = 0;
        /// @brief 분위수 값을 계산합니다. quantile ∈ [0.0, 1.0]
        virtual double   Quantile(double q) const = 0;
        virtual void     Reset()             = 0;
    };

    // ── Family 클래스 (레이블 기반 다차원 메트릭) ─────────────────────────
    //
    // RegisterCounterFamily / RegisterGaugeFamily / ... 를 통해 얻습니다.
    // With(labels)로 레이블 조합별 메트릭 인스턴스를 생성/조회합니다.
    // 동일한 레이블 집합을 반복 호출하면 같은 인스턴스를 반환합니다.

    class COREKIT_API CounterFamily
    {
    public:
        ~CounterFamily();
        /// @brief 주어진 레이블 집합에 해당하는 Counter를 반환합니다.
        std::shared_ptr<Counter> With(const Labels& labels = {});
    private:
        friend class MetricsCollector;
        struct Impl;
        std::shared_ptr<Impl> m_impl;
    };

    class COREKIT_API GaugeFamily
    {
    public:
        ~GaugeFamily();
        std::shared_ptr<Gauge> With(const Labels& labels = {});
    private:
        friend class MetricsCollector;
        struct Impl;
        std::shared_ptr<Impl> m_impl;
    };

    class COREKIT_API HistogramFamily
    {
    public:
        ~HistogramFamily();
        std::shared_ptr<Histogram> With(const Labels& labels = {});
    private:
        friend class MetricsCollector;
        struct Impl;
        std::shared_ptr<Impl> m_impl;
    };

    class COREKIT_API SummaryFamily
    {
    public:
        ~SummaryFamily();
        std::shared_ptr<Summary> With(const Labels& labels = {});
    private:
        friend class MetricsCollector;
        struct Impl;
        std::shared_ptr<Impl> m_impl;
    };

    // ── MetricsCollector ──────────────────────────────────────────────────
    class COREKIT_API MetricsCollector : public IModule
    {
    public:
        MetricsCollector();
        ~MetricsCollector();

        Result<void> Init()     override;
        void Shutdown()         override;

        // ── 레이블 없는 단일 메트릭 등록 ─────────────────────────────────
        std::shared_ptr<Counter>   RegisterCounter  (const std::string& name,
                                                     const std::string& help = "");
        std::shared_ptr<Gauge>     RegisterGauge    (const std::string& name,
                                                     const std::string& help = "");
        /// @param buckets 버킷 경계값 목록 (오름차순). +Inf 버킷은 자동 추가됩니다.
        std::shared_ptr<Histogram> RegisterHistogram(const std::string& name,
                                                     const std::string& help,
                                                     std::vector<double> buckets);
        /// @param windowSize 분위수 계산에 사용할 최근 관측값 개수 (기본: 1024)
        std::shared_ptr<Summary>   RegisterSummary  (const std::string& name,
                                                     const std::string& help,
                                                     size_t windowSize = 1024);

        // ── 레이블 기반 Family 등록 ───────────────────────────────────────
        /// 이름이 같은 Family를 다시 등록하면 기존 인스턴스를 반환합니다.
        std::shared_ptr<CounterFamily>   RegisterCounterFamily  (const std::string& name,
                                                                  const std::string& help = "");
        std::shared_ptr<GaugeFamily>     RegisterGaugeFamily    (const std::string& name,
                                                                  const std::string& help = "");
        std::shared_ptr<HistogramFamily> RegisterHistogramFamily(const std::string& name,
                                                                  const std::string& help,
                                                                  std::vector<double> buckets);
        std::shared_ptr<SummaryFamily>   RegisterSummaryFamily  (const std::string& name,
                                                                  const std::string& help,
                                                                  size_t windowSize = 1024);

        // ── 조회 ─────────────────────────────────────────────────────────
        std::shared_ptr<Counter>   GetCounter  (const std::string& name) const;
        std::shared_ptr<Gauge>     GetGauge    (const std::string& name) const;
        std::shared_ptr<Histogram> GetHistogram(const std::string& name) const;
        std::shared_ptr<Summary>   GetSummary  (const std::string& name) const;

        // ── 헬스체크 ─────────────────────────────────────────────────────
        /**
         * @brief HTTP GET /health 응답에 포함될 헬스체크 항목을 등록합니다.
         * @param name  체크 항목 이름 (예: "db", "redis")
         * @param check 체크 함수. true 반환 시 "ok", false 시 "fail"
         */
        void RegisterHealthCheck(const std::string& name,
                                  std::function<bool()> check);

        // ── 출력 ─────────────────────────────────────────────────────────
        std::string Render() const;

        // ── HTTP 서버 ─────────────────────────────────────────────────────
        Result<void> StartServer(int port);
        void         StopServer();
        bool         IsServerRunning() const;

    private:
        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };
}
