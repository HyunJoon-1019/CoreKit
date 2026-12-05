#pragma once
#include "../../CoreKitTypes.h"
#include <string>
#include <vector>
#include <functional>
#include <memory>

namespace CoreKit
{
    /// mDNS 서비스 항목
    struct COREKIT_API MDNSService
    {
        std::string name;          // 인스턴스 이름 ("My-PC")
        std::string type;          // 서비스 타입 ("_http._tcp.local.")
        std::string hostname;      // 호스트명 ("my-pc.local.")
        std::string ip;            // IPv4 주소 ("192.168.0.10")
        uint16_t    port = 0;
        std::vector<std::string> txtRecords; // TXT 레코드 ("key=value")
    };

    /// mDNS 서비스 발견 콜백
    /// @param service  발견/제거된 서비스
    /// @param added    true = 새로 발견, false = 네트워크에서 사라짐
    using MDNSDiscoverCallback = std::function<void(const MDNSService& service, bool added)>;

    /**
     * @brief mDNS (Multicast DNS) 서비스 등록 & 발견.
     *
     * RFC 6762 (mDNS) + RFC 6763 (DNS-SD) 구현.
     * LAN 내에서 `mypc.local` 형태의 이름 해석과
     * `_http._tcp` 같은 서비스 타입으로 장치를 검색합니다.
     *
     * @code
     * mDNS mdns;
     * mdns.Init();
     * // 서비스 등록 (나를 알림)
     * mdns.Register("MyServer", "_http._tcp", 8080, {"path=/api"});
     *
     * // 주변 서비스 탐색
     * auto devices = mdns.Discover("_http._tcp", 3000);
     * @endcode
     */
    class COREKIT_API mDNS : public IModule
    {
    public:
        mDNS();
        ~mDNS();

        Result<void> Init()     override;
        void         Shutdown() override;

        // ── 서비스 등록 (Advertise) ─────────────────────────────────────

        /// 서비스를 네트워크에 등록 (mDNS 응답자 시작)
        Result<void> Register(const std::string& name,
                              const std::string& serviceType,   // "_http._tcp"
                              uint16_t port,
                              const std::vector<std::string>& txtRecords = {});

        /// 등록 해제
        void Unregister();

        /// 등록 여부
        bool IsRegistered() const;

        // ── 서비스 탐색 (Browse) ────────────────────────────────────────

        /// 연속 탐색 시작 (발견/소멸 시 콜백)
        Result<void> Browse(const std::string& serviceType,
                            MDNSDiscoverCallback callback);

        /// 연속 탐색 중지
        void StopBrowse();

        /// 단발 탐색 (timeoutMs 동안 발견된 서비스 목록 반환)
        Result<std::vector<MDNSService>> Discover(
            const std::string& serviceType,
            uint32_t timeoutMs = 3000);

        // ── 이름 해석 ──────────────────────────────────────────────────

        /// mDNS 호스트명 → IP 해석 ("my-pc.local" → "192.168.0.10")
        Result<std::string> Resolve(const std::string& hostname,
                                    uint32_t timeoutMs = 2000);

    private:
        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };
}
