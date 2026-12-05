#pragma once
#include "../../CoreKitTypes.h"
#include <string>
#include <functional>
#include <memory>

namespace CoreKit
{
    /// DDNS 프로바이더
    enum class DDNSProvider
    {
        DuckDNS,        // https://www.duckdns.org
        NoIP,           // https://www.noip.com
        Cloudflare,     // Cloudflare DNS API (Zone + Record ID)
        Custom,         // 사용자 정의 URL 템플릿
    };

    /// DDNS 설정
    struct COREKIT_API DDNSConfig
    {
        DDNSProvider provider    = DDNSProvider::DuckDNS;
        std::string  domain;        // "myserver" (DuckDNS) 또는 FQDN
        std::string  token;         // API 토큰 / 비밀번호
        std::string  username;      // NoIP용 사용자명
        std::string  zoneId;        // Cloudflare Zone ID
        std::string  recordId;      // Cloudflare DNS Record ID
        std::string  customURL;     // Custom provider용 URL 템플릿
                                    // 플레이스홀더: {ip}, {domain}, {token}
        uint32_t     intervalMs = 600000; // IP 체크 주기 (기본: 10분)
    };

    /// DDNS 갱신 콜백
    using DDNSUpdateCallback = std::function<void(bool success,
                                                   const std::string& newIP,
                                                   const std::string& message)>;

    /**
     * @brief DDNS (Dynamic DNS) 자동 갱신 서비스.
     *
     * 공인 IP 변경을 감지하여 DDNS 서비스에 자동으로 업데이트합니다.
     * 지원 프로바이더: DuckDNS, No-IP, Cloudflare, Custom URL.
     *
     * @code
     * DDNSUpdater ddns;
     * ddns.Init();
     * ddns.Configure({
     *     DDNSProvider::DuckDNS,
     *     "myserver",       // myserver.duckdns.org
     *     "your-token-here"
     * });
     * ddns.SetOnUpdate([](bool ok, auto& ip, auto& msg) {
     *     std::cout << "IP 갱신: " << ip << std::endl;
     * });
     * ddns.Start(); // 10분마다 자동 체크
     * @endcode
     */
    class COREKIT_API DDNSUpdater : public IModule
    {
    public:
        DDNSUpdater();
        ~DDNSUpdater();

        Result<void> Init()     override;
        void         Shutdown() override;

        /// 설정 적용
        void Configure(const DDNSConfig& config);

        /// 자동 갱신 시작
        Result<void> Start();

        /// 자동 갱신 중지
        void Stop();

        /// 실행 중 여부
        bool IsRunning() const;

        /// 즉시 1회 갱신
        Result<void> UpdateNow();

        /// 현재 등록된 IP
        std::string GetCurrentIP() const;

        /// 마지막 갱신 시각 (ISO 8601)
        std::string GetLastUpdateTime() const;

        /// 갱신 콜백
        void SetOnUpdate(DDNSUpdateCallback callback);

        /// 에러 콜백
        void SetOnError(ErrorCallback callback);

    private:
        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };
}
