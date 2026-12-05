#pragma once
#include "../../CoreKitTypes.h"
#include <string>
#include <vector>
#include <memory>
#include <functional>

namespace CoreKit
{
    /// SSDP 디스커버리 결과
    struct COREKIT_API SSDPDevice
    {
        std::string location;        // 디바이스 설명 XML URL
        std::string server;          // SERVER 헤더 값
        std::string st;              // Search Target (ST)
        std::string usn;             // Unique Service Name
    };

    using SSDPDiscoverCallback = std::function<void(const SSDPDevice& device)>;

    /**
     * @brief UPnP SSDP (Simple Service Discovery Protocol) 클라이언트.
     *
     * 239.255.255.250:1900 멀티캐스트로 M-SEARCH 요청을 보내
     * 네트워크의 UPnP 디바이스를 탐색합니다.
     * PortMapper 내부에서 UPnP IGD 게이트웨이 탐색에 사용됩니다.
     *
     * @code
     * SSDP ssdp;
     * ssdp.Init();
     * auto devices = ssdp.Search("ssdp:all", 3000);
     * for (auto& d : devices.Value())
     *     std::cout << d.location << std::endl;
     * @endcode
     */
    class COREKIT_API SSDP : public IModule
    {
    public:
        SSDP();
        ~SSDP();

        Result<void> Init()     override;
        void         Shutdown() override;

        /// M-SEARCH 요청을 보내고 응답을 수집합니다.
        /// @param searchTarget  ST값 (예: "ssdp:all", "urn:schemas-upnp-org:device:InternetGatewayDevice:1")
        /// @param timeoutMs     응답 대기 시간 (밀리초)
        /// @return              발견된 디바이스 목록
        Result<std::vector<SSDPDevice>> Search(const std::string& searchTarget,
                                               uint32_t timeoutMs = 3000);

        /// 비동기 M-SEARCH — 디바이스 발견할 때마다 콜백 호출
        /// @param searchTarget  ST값
        /// @param callback      디바이스 발견 콜백
        /// @param timeoutMs     응답 대기 시간 (밀리초)
        void SearchAsync(const std::string& searchTarget,
                         SSDPDiscoverCallback callback,
                         uint32_t timeoutMs = 3000);

    private:
        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };
}
