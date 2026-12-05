#pragma once
#include "../../CoreKitTypes.h"
#include <future>

namespace CoreKit
{
    class COREKIT_API UDPClient : public IModule
    {
    public:
        UDPClient();
        ~UDPClient();

        Result<void> Init() override;
        void Shutdown() override;

        void SetMode(SocketMode mode); // Default: Async
        void SetSecurityMode(SecurityMode mode); // Default: Plain
        void SetVerifyCertificate(bool verify);  // Default: true

        Result<void> SendTo(const std::string& ip, int port,
                            const BYTE* data, size_t size);
        
        Result<size_t> RecvFrom(BYTE* buffer, size_t bufferSize,
                                std::string& fromIP, int& fromPort,
                                uint32_t timeoutMs = 5000); // Sync only

        Result<void> BindLocal(int localPort); // Bind local port to receive responses

        // ---- C++17 Async API 래핑 --------------------------------------------
        std::future<Result<void>> SendToAsync(const std::string& ip, int port, const BYTE* data, size_t size)
        {
            // Note: Since data points to memory that might be freed, it's safer to copy if really asynchronous,
            // but typical SendTo doesn't block long. For full async safety, data should be copied or passed by value.
            std::vector<BYTE> dataCopy(data, data + size);
            return std::async(std::launch::async, [this, ip, port, dataCopy = std::move(dataCopy)]() {
                return this->SendTo(ip, port, dataCopy.data(), dataCopy.size());
            });
        }

        void SetOnReceived(UDPClientRecvCallback callback);
        void SetOnError   (ErrorCallback         callback);

        // ── Broadcast ─────────────────────────────────────────────────
        /// @brief 브로드캐스트 전송을 활성화합니다. (255.255.255.255 또는 서브넷 브로드캐스트)
        Result<void> EnableBroadcast(bool enable);

        // ── Multicast ─────────────────────────────────────────────────
        /// @brief 멀티캐스트 그룹에 가입합니다. (수신 전용, BindLocal 필요)
        Result<void> JoinMulticastGroup (const std::string& groupIP,
                                         const std::string& interfaceIP = "");
        Result<void> LeaveMulticastGroup(const std::string& groupIP,
                                         const std::string& interfaceIP = "");
        /// @brief 멀티캐스트 패킷의 TTL(홉 수)을 설정합니다. (기본: 1 = 로컬 서브넷)
        Result<void> SetMulticastTTL(int ttl);
        /// @brief 멀티캐스트 패킷의 발신 인터페이스를 설정합니다.
        Result<void> SetMulticastInterface(const std::string& interfaceIP);

    private:
        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };
}
