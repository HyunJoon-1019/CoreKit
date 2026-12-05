#pragma once
#include "../CoreKitTypes.h"
#include <string>
#include <functional>
#include <unordered_map>
#include <vector>

namespace CoreKit
{
    /**
     * @brief RFC 6455 WebSocket 클라이언트.
     *
     * mbedTLS(TLS) + 원시 소켓 위에서 WebSocket 핸드셰이크와 프레이밍을 직접 구현합니다.
     * 외부 라이브러리 의존 없이 CoreKit 내장 기능만 사용합니다.
     *
     * @code
     * WSClient ws;
     * ws.Init();
     * ws.SetOnMessage([](bool binary, const uint8_t* d, size_t n) {
     *     std::string msg(reinterpret_cast<const char*>(d), n);
     * });
     * ws.Connect("ws://echo.websocket.org/");
     * ws.SendText("Hello WebSocket!");
     * @endcode
     */
    class COREKIT_API WSClient : public IModule
    {
    public:
        WSClient();
        ~WSClient();

        Result<void> Init()     override;
        void Shutdown() override;

        /**
         * @brief WebSocket 서버에 연결합니다.
         * @param url  "ws://host[:port][/path]" 또는 "wss://host[:port][/path]"
         */
        Result<void> Connect(const std::string& url);
        void Disconnect();
        bool IsConnected() const;

        /// @brief UTF-8 텍스트 메시지를 전송합니다.
        Result<void> SendText  (const std::string& text);
        /// @brief 바이너리 메시지를 전송합니다.
        Result<void> SendBinary(const uint8_t* data, size_t size);
        /// @brief Ping 프레임을 전송합니다. (자동 Pong 응답 포함)
        Result<void> Ping(const std::string& payload = "");

        /// @brief 추가 HTTP 업그레이드 헤더를 설정합니다. (Connect 전 호출)
        void SetExtraHeader(const std::string& key, const std::string& value);
        /// @brief TLS 인증서 검증 여부를 설정합니다. (기본: true)
        void SetVerifyCertificate(bool verify);
        /// @brief 연결 타임아웃을 설정합니다. (기본: 10,000 ms)
        void SetConnectTimeout(uint32_t ms);
        /**
         * @brief 비정상 연결 끊김 시 자동 재연결을 설정합니다.
         * @param enable       true = 활성화
         * @param maxRetries   최대 재시도 횟수. -1 이면 무한 재시도 (기본: 5)
         * @param initialDelay 첫 재시도 대기 시간 ms (기본: 1,000). 이후 2배씩 증가, 최대 30초
         */
        void SetAutoReconnect(bool enable, int maxRetries = 5,
                              uint32_t initialDelay = 1000);

        // ── 콜백 ──────────────────────────────────────────────────────
        /// @param isBinary true = 바이너리, false = 텍스트
        void SetOnMessage   (std::function<void(bool isBinary,
                                                const uint8_t* data, size_t size)> cb);
        void SetOnConnected (std::function<void()> cb);
        void SetOnDisconnected(std::function<void(int code, const std::string& reason)> cb);
        void SetOnError     (ErrorCallback cb);

    private:
        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };
}
