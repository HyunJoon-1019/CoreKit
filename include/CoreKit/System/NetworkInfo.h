#pragma once
#include "../CoreKitTypes.h"
#include <string>
#include <vector>
#include <memory>

namespace CoreKit
{
    /// 네트워크 인터페이스 정보
    struct COREKIT_API NetworkInterface
    {
        std::string name;           // "이더넷", "Wi-Fi"
        std::string ip;             // 로컬 IP (192.168.x.x)
        std::string subnet;         // 서브넷 마스크
        std::string gateway;        // 기본 게이트웨이
        std::string mac;            // MAC 주소 (AA:BB:CC:DD:EE:FF)
        bool        isUp      = false;
        bool        isLoopback = false;
    };

    /// NAT 환경 분석 결과
    struct COREKIT_API NATInfo
    {
        std::string localIP;        // 로컬 사설 IP
        std::string publicIP;       // 외부 공인 IP (api.ipify.org)
        std::string gatewayIP;      // 기본 게이트웨이
        bool        isCGNAT     = false;  // Carrier-Grade NAT (100.64.0.0/10)
        bool        isDoubleNAT = false;  // 이중 NAT (게이트웨이도 사설 IP)
        bool        isPrivate   = false;  // 공인 IP 자체가 사설 대역
        std::string error;
        bool IsOk() const { return error.empty(); }
    };

    /**
     * @brief 네트워크 환경 분석 유틸리티.
     *
     * 로컬 인터페이스 목록, 게이트웨이, 공인 IP 조회,
     * CGNAT/이중NAT 감지를 제공합니다.
     *
     * @code
     * NetworkInfo ni;
     * ni.Init();
     * auto nat = ni.AnalyzeNAT();
     * if (nat.isCGNAT)
     *     std::cout << "CGNAT 환경 — 포트포워딩 불가능!" << std::endl;
     * @endcode
     */
    class COREKIT_API NetworkInfo : public IModule
    {
    public:
        NetworkInfo();
        ~NetworkInfo();

        Result<void> Init()     override;
        void         Shutdown() override;

        /// 활성 네트워크 인터페이스 목록
        Result<std::vector<NetworkInterface>> GetInterfaces() const;

        /// 기본 게이트웨이 IP
        Result<std::string> GetDefaultGateway() const;

        /// 로컬 사설 IP (기본 인터페이스)
        Result<std::string> GetLocalIP() const;

        /// 공인 IP 조회 (외부 API: https://api.ipify.org)
        Result<std::string> GetPublicIP() const;

        /// NAT 환경 종합 분석 (CGNAT / 이중NAT 감지)
        NATInfo AnalyzeNAT() const;

        /// IPv4가 사설 대역인지 확인 (10.x / 172.16-31.x / 192.168.x)
        static bool IsPrivateIP(const std::string& ip);

        /// IPv4가 CGNAT 대역인지 확인 (100.64.0.0/10)
        static bool IsCGNATRange(const std::string& ip);

    private:
        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };
}
