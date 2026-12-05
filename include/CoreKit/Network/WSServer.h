#pragma once
#include "../CoreKitTypes.h"
#include <string>
#include <functional>
#include <vector>
#include <cstdint>

namespace CoreKit
{
    /**
     * @brief RFC 6455 WebSocket 서버.
     *
     * 멀티 클라이언트를 지원하는 스레드 안전 WebSocket 서버입니다.
     * mbedTLS 기반 WSS(TLS) 모드를 지원합니다.
     * 각 세션은 독립적인 수신 스레드로 관리됩니다.
     *
     * 서버 → 클라이언트 프레임은 RFC 6455 §5.1에 따라 마스킹하지 않습니다.
     * 클라이언트 → 서버 프레임이 마스킹되지 않으면 세션을 종료합니다.
     *
     * @code
     * WSServer srv;
     * srv.Init();
     * srv.SetOnMessage([](uint64_t id, bool bin, const uint8_t* d, size_t n) {
     *     // echo back
     *     srv.SendBinary(id, d, n);
     * });
     * srv.Listen(8765);
     * @endcode
     */
    class COREKIT_API WSServer : public IModule
    {
    public:
        WSServer();
        ~WSServer();

        Result<void> Init()     override;
        void Shutdown() override;

        /**
         * @brief 지정 포트에서 WebSocket 연결 수락을 시작합니다.
         * @param port  수신 포트 (0이면 OS가 자동 할당)
         * @param tls   true이면 WSS 모드 (SetCertificate 선행 필요)
         */
        Result<void> Listen(uint16_t port, bool tls = false);
        void     Stop();
        bool     IsListening() const;

        /// @brief 실제 바인딩된 포트를 반환합니다. (Listen 전이면 0)
        uint16_t GetPort() const;

        // ── TLS (Listen 전 호출) ──────────────────────────────────────
        /// @brief 서버 인증서와 개인키를 PEM 문자열로 설정합니다.
        void SetCertificate(const std::string& certPem, const std::string& keyPem);
        /// @brief 클라이언트 인증서 검증(mTLS) 여부를 설정합니다. (기본: false)
        void SetVerifyClient(bool verify);

        // ── 브로드캐스트 ──────────────────────────────────────────────
        /// @brief 연결된 모든 클라이언트에게 텍스트 메시지를 전송합니다.
        void BroadcastText  (const std::string& text);
        /// @brief 연결된 모든 클라이언트에게 바이너리 메시지를 전송합니다.
        void BroadcastBinary(const uint8_t* data, size_t size);

        // ── 개별 세션 송신 ────────────────────────────────────────────
        Result<void> SendText  (uint64_t sessionId, const std::string& text);
        Result<void> SendBinary(uint64_t sessionId, const uint8_t* data, size_t size);

        /**
         * @brief 특정 클라이언트 연결을 종료합니다.
         * @param sessionId  대상 세션 ID
         * @param code       WebSocket 종료 코드 (기본: 1000 = 정상 종료)
         * @param reason     종료 이유 문자열 (UTF-8)
         */
        void Kick(uint64_t sessionId, int code = 1000, const std::string& reason = "");

        // ── Ping ──────────────────────────────────────────────────────
        /// @brief 특정 세션에 Ping 프레임을 전송합니다.
        Result<void> Ping(uint64_t sessionId, const std::string& payload = "");
        /// @brief 모든 연결된 클라이언트에 Ping 프레임을 전송합니다.
        void PingAll(const std::string& payload = "");

        // ── 세션 조회 ─────────────────────────────────────────────────
        std::vector<uint64_t> GetSessionIds()    const;
        size_t                GetSessionCount()  const;
        /// @brief 세션의 원격 IP를 반환합니다. 세션이 없으면 빈 문자열.
        std::string           GetRemoteIp(uint64_t sessionId) const;

        // ── 콜백 ──────────────────────────────────────────────────────
        /// @param sessionId  연결된 클라이언트 세션 ID
        /// @param remoteIp   클라이언트 IP 주소
        void SetOnConnected   (std::function<void(uint64_t sessionId,
                                                   const std::string& remoteIp)> cb);
        /// @param code    WebSocket 종료 코드
        /// @param reason  종료 이유 문자열
        void SetOnDisconnected(std::function<void(uint64_t sessionId,
                                                   int code,
                                                   const std::string& reason)> cb);
        /// @param isBinary true = 바이너리, false = 텍스트
        void SetOnMessage     (std::function<void(uint64_t sessionId,
                                                   bool isBinary,
                                                   const uint8_t* data,
                                                   size_t size)> cb);
        void SetOnError       (std::function<void(const std::string& error)> cb);

    private:
        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };
}
