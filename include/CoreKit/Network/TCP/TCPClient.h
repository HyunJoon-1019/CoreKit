#pragma once
#include "../../CoreKitTypes.h"
#include <future>

namespace CoreKit
{
    class COREKIT_API TCPClient : public IModule
    {
    public:
        TCPClient();
        ~TCPClient();

        Result<void> Init() override;
        void Shutdown() override;

        void SetMode(SocketMode mode); // Default: Async
        void SetSecurityMode(SecurityMode mode); // Default: Plain
        void SetVerifyCertificate(bool verify);  // Default: true

        Result<void> Connect(const std::string& ip, int port);
        void Disconnect();
        bool IsConnected() const;

        Result<void> Send(const BYTE* data, size_t size);
        Result<size_t> Recv(BYTE* buffer, size_t bufferSize, uint32_t timeoutMs = 5000); // Sync only

        /**
         * @brief Connect를 비동기로 수행합니다.
         *
         * @warning 반환된 future가 완료될 때까지 이 TCPClient 인스턴스가
         *          반드시 살아있어야 합니다. future.get() 전에 TCPClient를
         *          소멸하면 use-after-free가 발생합니다.
         */
        std::future<Result<void>> ConnectAsync(const std::string& ip, int port)
        {
            return std::async(std::launch::async, [this, ip, port]() {
                return this->Connect(ip, port);
            });
        }

        void SetOnConnected   (TCPClientCallback     callback);
        void SetOnDisconnected(TCPClientCallback     callback);
        void SetOnReceived    (TCPClientRecvCallback callback);
        void SetOnError       (ErrorCallback         callback);

        std::string GetRemoteIP  () const;
        int         GetRemotePort() const;

        /**
         * @brief 연결이 끊겼을 때 자동으로 재연결을 시도합니다.
         * @param enable        true 이면 자동 재연결 활성화 (기본: false)
         * @param maxRetries    최대 재시도 횟수 (기본: 5)
         * @param initialDelayMs 첫 재시도까지 대기 시간 ms (이후 2배씩 증가, 최대 30초, 기본: 1000)
         */
        void SetAutoReconnect(bool enable,
                              uint32_t maxRetries    = 5,
                              uint32_t initialDelayMs = 1000);

        /**
         * @brief 수신 데이터의 프레이밍 모드를 설정합니다.
         *
         * Connect() 호출 전에 설정해야 합니다.
         * - Raw           : 수신 즉시 콜백 (기본값)
         * - LengthPrefix  : 4바이트(LE) 길이 프리픽스로 완전한 메시지 조립 후 콜백
         * - LineDelimited : '\\n' 구분자로 한 줄 조립 후 콜백
         */
        void SetFraming(FramingMode mode);

    private:
        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };
}
