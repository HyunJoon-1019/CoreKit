#pragma once
#include "../../CoreKitTypes.h"
#include "TCPSession.h"

namespace CoreKit
{
    class COREKIT_API TCPServer : public IModule
    {
    public:
        TCPServer();
        ~TCPServer();

        Result<void> Init() override;
        void Shutdown() override;

        Result<void> Listen(int port, int backlog = 128);
        void Stop();

        void SetOnConnected   (TCPConnectedCallback    callback);
        void SetOnDisconnected(TCPDisconnectedCallback callback);
        void SetOnReceived    (TCPServerRecvCallback   callback);
        void SetOnError       (ErrorCallback           callback);

        void SetSecurityMode  (SecurityMode mode);
        Result<void> SetCertificate(const std::string& certPath, const std::string& keyPath);

        /**
         * @brief 수신 데이터의 프레이밍 모드를 설정합니다. Listen() 전에 호출하세요.
         * TCPClient::SetFraming()과 동일한 FramingMode를 사용하여 대칭을 맞출 수 있습니다.
         */
        void SetFraming(FramingMode mode);

        std::vector<std::shared_ptr<TCPSession>> GetSessions() const;
        void DisconnectAll();

        int  GetPort        () const;
        bool IsListening    () const;
        int  GetSessionCount() const;

    private:
        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };
}
