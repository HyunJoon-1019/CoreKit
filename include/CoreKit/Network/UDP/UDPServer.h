#pragma once
#include "../../CoreKitTypes.h"
#include <future>

namespace CoreKit
{
    class COREKIT_API UDPServer : public IModule
    {
    public:
        UDPServer();
        ~UDPServer();

        Result<void> Init() override;
        void Shutdown() override;

        void SetMode(SocketMode mode); // Default: Async
        void SetSecurityMode(SecurityMode mode); // Default: Plain
        Result<void> SetCertificate(const std::string& certPath, const std::string& keyPath); // For DTLS

        Result<void> Bind(int port);
        void Stop();

        Result<void> SendTo(const std::string& ip, int port,
                            const BYTE* data, size_t size);
        
        Result<size_t> RecvFrom(BYTE* buffer, size_t bufferSize,
                                std::string& fromIP, int& fromPort,
                                uint32_t timeoutMs = 5000); // Sync only

        // ---- C++17 Async API 래핑 --------------------------------------------
        std::future<Result<void>> SendToAsync(const std::string& ip, int port, const BYTE* data, size_t size)
        {
            std::vector<BYTE> dataCopy(data, data + size);
            return std::async(std::launch::async, [this, ip, port, dataCopy = std::move(dataCopy)]() {
                return this->SendTo(ip, port, dataCopy.data(), dataCopy.size());
            });
        }

        void SetOnReceived(UDPServerRecvCallback callback);
        void SetOnError   (ErrorCallback         callback);

        int  GetPort() const;
        bool IsBound() const;

        // ── Multicast ──────────────────────────────────────────────────
        /// @brief 멀티캐스트 그룹에 가입합니다. (224.0.0.0 ~ 239.255.255.255)
        /// @param interfaceIP 수신에 사용할 로컬 인터페이스 IP ("" = 시스템 기본값)
        Result<void> JoinMulticastGroup (const std::string& groupIP,
                                         const std::string& interfaceIP = "");
        Result<void> LeaveMulticastGroup(const std::string& groupIP,
                                         const std::string& interfaceIP = "");

    private:
        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };
}
