#pragma once
#include "../../CoreKitTypes.h"
#include <string>
#include <memory>

namespace CoreKit
{
    /// NAT 타입 분류 (RFC 3489 기반)
    enum class NATType
    {
        Unknown,
        OpenInternet,        // NAT 없음 (직접 접속 가능)
        FullCone,            // 가장 관대한 NAT (P2P 용이)
        RestrictedCone,      // IP 제한 NAT
        PortRestricted,      // IP + 포트 제한 NAT
        Symmetric,           // 가장 엄격한 NAT (P2P 어려움)
        Blocked,             // UDP 자체가 차단됨
    };

    /// STUN 쿼리 결과
    struct COREKIT_API STUNResult
    {
        std::string publicIP;          // 공인 IP
        uint16_t    publicPort = 0;    // 매핑된 외부 포트
        NATType     natType    = NATType::Unknown;
        std::string error;
        bool IsOk()  const { return error.empty(); }
    };

    /**
     * @brief RFC 5389 STUN 클라이언트.
     *
     * NAT 뒤에서 공인 IP:포트를 확인하고, NAT 타입을 감지합니다.
     * 내부적으로 CoreKit::UDPClient를 사용하여 STUN Binding Request를 전송합니다.
     *
     * @code
     * STUN stun;
     * stun.Init();
     * auto result = stun.Query();
     * if (result.IsOk())
     *     std::cout << "공인 주소: " << result.publicIP << ":" << result.publicPort;
     * @endcode
     */
    class COREKIT_API STUN : public IModule
    {
    public:
        STUN();
        ~STUN();

        Result<void> Init()     override;
        void         Shutdown() override;

        /// STUN 서버 설정 (기본: stun.l.google.com:19302)
        void SetServer(const std::string& host, uint16_t port = 19302);

        /// 공인 IP:포트 확인 (단일 Binding Request)
        STUNResult Query(uint32_t timeoutMs = 3000);

        /// NAT 타입 감지 (두 서버에 교차 쿼리, RFC 3489 알고리즘)
        STUNResult DetectNATType(uint32_t timeoutMs = 5000);

    private:
        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };
}
