#pragma once
#include "../../CoreKitTypes.h"
#include "MailMessage.h"
#include <future>

namespace CoreKit
{
    /**
     * @brief SMTP 프로토콜 기반 메일 발송 클라이언트.
     *
     * 내부적으로 CoreKit::TCPClient를 사용하며, Plain / STARTTLS 보안 모드를 지원합니다.
     * SMTP 인증(PLAIN, LOGIN)을 통해 외부 메일 서버에 로그인할 수 있습니다.
     *
     * @code
     * SMTPClient client;
     * client.Init();
     * client.Connect("smtp.example.com", 587);
     * client.Authenticate("user", "password");
     * client.Send(message);
     * client.Disconnect();
     * @endcode
     */
    class COREKIT_API SMTPClient : public IModule
    {
    public:
        SMTPClient();
        ~SMTPClient();

        Result<void> Init() override;
        void Shutdown() override;

        // ── 연결 ────────────────────────────────────────────────────────
        Result<void> Connect(const std::string& host, int port = 25);
        void Disconnect();
        bool IsConnected() const;

        // ── 보안 ────────────────────────────────────────────────────────
        void SetSecurityMode(SecurityMode mode);    // Default: Plain
        void SetVerifyCertificate(bool verify);     // Default: true

        // ── 인증 (EHLO 이후 호출) ────────────────────────────────────────
        Result<void> Authenticate(const std::string& user, const std::string& password);

        // ── 메일 발송 ──────────────────────────────────────────────────
        Result<void> Send(const MailMessage& message);

        /// 비동기 발송. 완료 시 callback이 호출됩니다.
        void SendAsync(const MailMessage& message,
                       std::function<void(Result<void>)> callback);

        /// std::future 기반 비동기 발송.
        std::future<Result<void>> SendFuture(const MailMessage& message)
        {
            return std::async(std::launch::async, [this, message]() {
                return this->Send(message);
            });
        }

        // ── 설정 ────────────────────────────────────────────────────────
        void SetTimeout(uint32_t timeoutMs);           // 기본: 30000
        void SetHelloName(const std::string& name);    // EHLO 이름, 기본: "CoreKit"

        // ── 콜백 ────────────────────────────────────────────────────────
        void SetOnError(ErrorCallback callback);

    private:
        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };
}
