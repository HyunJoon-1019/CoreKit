#pragma once
#include "../../CoreKitTypes.h"
#include "MailMessage.h"

namespace CoreKit
{
    using MailReceivedCallback = std::function<void(const MailMessage& message)>;

    /**
     * @brief SMTP 프로토콜 기반 메일 수신 서버.
     *
     * 내부적으로 CoreKit::TCPServer를 사용하며, 클라이언트로부터 SMTP 명령을 수신하여
     * 메일 데이터를 파싱하고 콜백을 발동합니다.
     *
     * SetMailboxPath()를 설정하면 수신된 메일을 .eml 파일로 자동 저장합니다.
     *
     * @code
     * SMTPServer server;
     * server.Init();
     * server.SetOnMailReceived([](const MailMessage& msg) {
     *     std::cout << "From: " << msg.from.address << "\n";
     *     std::cout << "Subject: " << msg.subject << "\n";
     * });
     * server.Listen(2525);
     * @endcode
     */
    class COREKIT_API SMTPServer : public IModule
    {
    public:
        SMTPServer();
        ~SMTPServer();

        Result<void> Init() override;
        void Shutdown() override;

        // ── 서버 시작/정지 ──────────────────────────────────────────────
        Result<void> Listen(int port = 25, int backlog = 128);
        void Stop();
        bool IsListening() const;

        // ── 보안 ────────────────────────────────────────────────────────
        void SetSecurityMode(SecurityMode mode);
        Result<void> SetCertificate(const std::string& certPath,
                                    const std::string& keyPath);

        // ── 메일 저장 ──────────────────────────────────────────────────
        /// 수신된 메일을 .eml 파일로 자동 저장할 디렉토리 경로를 설정합니다.
        /// 미설정 시 파일 저장하지 않고 콜백만 발동합니다.
        void SetMailboxPath(const std::string& path);

        // ── 서버 설정 ──────────────────────────────────────────────────
        /// SMTP 배너에 표시될 서버 이름. 기본: "CoreKit SMTP"
        void SetServerName(const std::string& name);

        /// 수신 허용할 최대 메일 크기 (바이트). 기본: 10MB
        void SetMaxMessageSize(size_t bytes);

        // ── 콜백 ────────────────────────────────────────────────────────
        void SetOnMailReceived(MailReceivedCallback callback);
        void SetOnError(ErrorCallback callback);

        // ── 상태 ────────────────────────────────────────────────────────
        int  GetPort() const;
        int  GetSessionCount() const;

    private:
        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };
}
