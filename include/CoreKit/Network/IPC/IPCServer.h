#pragma once
#include "../../CoreKitTypes.h"
#include <functional>
#include <string>

namespace CoreKit
{
    /**
     * @brief 프로세스 간 통신(IPC) 서버.
     *
     * - Windows : Named Pipe  (\\.\pipe\<name>)
     * - POSIX   : Unix Domain Socket (/tmp/<name>.sock)
     *
     * 4바이트(little-endian) 길이 프리픽스로 메시지를 프레이밍합니다.
     * 클라이언트는 한 번에 하나씩 수락하며, 연결이 끊기면 자동으로 다음 연결을 대기합니다.
     *
     * @code
     * IPCServer server;
     * server.Init();
     * server.SetOnReceived([](const uint8_t* d, size_t n) { ... });
     * server.Listen("my_service");
     * @endcode
     */
    class COREKIT_API IPCServer : public IModule
    {
    public:
        IPCServer();
        ~IPCServer();

        Result<void> Init()     override;
        void Shutdown() override;

        /// @brief 지정한 이름으로 파이프/소켓을 열고 클라이언트 연결을 대기합니다.
        Result<void> Listen(const std::string& name);

        void Close();
        bool IsListening() const;

        /// @brief 현재 연결된 클라이언트에 데이터를 송신합니다. (4바이트 길이 프리픽스 자동 추가)
        Result<void> Send(const uint8_t* data, size_t size);

        void SetOnReceived          (IPCRecvCallback callback);
        void SetOnClientConnected   (std::function<void()> callback);
        void SetOnClientDisconnected(std::function<void()> callback);

    private:
        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };
}
