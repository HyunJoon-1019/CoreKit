#pragma once
#include "../../CoreKitTypes.h"
#include <string>
#include <vector>
#include <memory>
#include <chrono>

namespace CoreKit
{
    /// NAT 프로토콜 타입
    enum class NATProtocol { UPnP, NATPMP, Unknown };

    /// 포트 매핑 프로토콜
    enum class MappingProto { TCP, UDP };

    /// 포트 매핑 항목
    struct COREKIT_API PortMapping
    {
        MappingProto protocol;
        uint16_t     externalPort;
        uint16_t     internalPort;
        std::string  internalIP;
        std::string  description;
        uint32_t     leaseDuration = 0;   // 0 = 영구
        bool         enabled       = true;
    };

    /// 게이트웨이 정보 (UPnP / NAT-PMP 탐지 결과)
    struct COREKIT_API GatewayInfo
    {
        NATProtocol protocol     = NATProtocol::Unknown;
        std::string controlURL;       // UPnP IGD control URL
        std::string serviceType;      // UPnP service URN
        std::string gatewayIP;
        std::string externalIP;       // 게이트웨이의 외부 IP
        std::string friendlyName;     // 공유기 이름
        std::string error;
        bool IsOk() const { return error.empty(); }
    };

    /**
     * @brief UPnP IGD + NAT-PMP 통합 포트 매핑 관리자.
     *
     * 공유기의 포트포워딩을 코드로 자동 설정/해제합니다.
     * UPnP IGD를 먼저 시도하고, 실패 시 NAT-PMP로 폴백합니다.
     *
     * @code
     * PortMapper pm;
     * pm.Init();
     * auto gw = pm.Discover();
     * if (gw.IsOK())
     *     pm.AddMapping(MappingProto::TCP, 8080, 8080, "MyServer");
     * @endcode
     */
    class COREKIT_API PortMapper : public IModule
    {
    public:
        PortMapper();
        ~PortMapper();

        Result<void> Init()     override;
        void         Shutdown() override;

        /// 게이트웨이 탐지 (UPnP SSDP → NAT-PMP 순 시도)
        Result<GatewayInfo> Discover(uint32_t timeoutMs = 3000);

        /// 포트 매핑 추가
        Result<void> AddMapping(MappingProto proto,
                                uint16_t     externalPort,
                                uint16_t     internalPort,
                                const std::string& description  = "CoreKit",
                                uint32_t     leaseDuration = 3600);

        /// 포트 매핑 제거
        Result<void> RemoveMapping(MappingProto proto, uint16_t externalPort);

        /// 현재 매핑 목록 조회 (UPnP 전용)
        Result<std::vector<PortMapping>> ListMappings();

        /// 게이트웨이 경유 외부 IP 조회
        Result<std::string> GetExternalIP();

        /// 특정 외부 포트 사용 가능 여부
        Result<bool> IsPortAvailable(MappingProto proto, uint16_t externalPort);

        /// Shutdown 시 등록한 매핑을 자동 제거할지 여부 (기본: true)
        void SetAutoCleanup(bool enable);

    private:
        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };
}
