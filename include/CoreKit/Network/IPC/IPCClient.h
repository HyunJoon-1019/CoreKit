#pragma once
#include "../../CoreKitTypes.h"
#include <functional>
#include <string>

namespace CoreKit
{
    /**
     * @brief 프로세스 간 통신(IPC) 클라이언트.
     *
     * - Windows : Named Pipe  (\\.\pipe\<name>)
     * - POSIX   : Unix Domain Socket (/tmp/<name>.sock)
     *
     * IPCServer 와 동일한 4바이트 길이 프리픽스 프레이밍을 사용합니다.
     *
     * @code
     * IPCClient client;
     * client.Init();
     * client.SetOnReceived([](const uint8_t* d, size_t n) { ... });
     * client.Connect("my_service");
     * client.Send(data, size);
     * @endcode
     */
    class COREKIT_API IPCClient : public IModule
    {
    public:
        IPCClient();
        ~IPCClient();

        Result<void> Init()     override;
        void Shutdown() override;

        Result<void> Connect(const std::string& name);
        void Disconnect();
        bool IsConnected() const;

        /// @brief Connect() 타임아웃(ms). 기본값 5000ms.
        void SetConnectTimeout(uint32_t ms);

        /// @brief 서버로 데이터를 송신합니다. (4바이트 길이 프리픽스 자동 추가)
        Result<void> Send(const uint8_t* data, size_t size);

        void SetOnReceived   (IPCRecvCallback callback);
        void SetOnDisconnected(std::function<void()> callback);

    private:
        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };
}
