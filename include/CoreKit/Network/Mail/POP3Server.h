#pragma once
#include "../../CoreKitTypes.h"
#include "MailMessage.h"
#include <unordered_map>

namespace CoreKit
{
    using POP3AuthCallback = std::function<bool(const std::string& user, const std::string& pass)>;

    /**
     * @brief POP3 메일 수신 서버 (RFC 1939).
     *
     * 메일 클라이언트(Outlook, Thunderbird 등)가 메일함에서 메일을 가져가는 프로토콜입니다.
     * SetMailboxPath()로 지정된 디렉토리의 .eml 파일을 제공합니다.
     *
     * 지원 명령: USER, PASS, STAT, LIST, RETR, DELE, QUIT, NOOP, RSET, TOP, UIDL, CAPA
     *
     * @code
     * POP3Server server;
     * server.Init();
     * server.SetMailboxPath("./mailbox");
     * server.SetAuthCallback([](auto& user, auto& pass) { return user == "admin"; });
     * server.Listen(110);
     * @endcode
     */
    class COREKIT_API POP3Server : public IModule
    {
    public:
        POP3Server();
        ~POP3Server();

        Result<void> Init() override;
        void Shutdown() override;

        // ── 서버 제어 ──────────────────────────────────────────────
        Result<void> Listen(int port = 110, int backlog = 128);
        void Stop();
        bool IsListening() const;

        // ── 설정 ──────────────────────────────────────────────────
        void SetMailboxPath(const std::string& path);
        void SetServerName(const std::string& name);         // 기본: "CoreKit POP3"
        void SetAuthCallback(POP3AuthCallback callback);

        // ── 보안 ──────────────────────────────────────────────────
        void SetSecurityMode(SecurityMode mode);
        Result<void> SetCertificate(const std::string& certPath, const std::string& keyPath);

        // ── 콜백 ──────────────────────────────────────────────────
        void SetOnError(ErrorCallback callback);

        // ── 상태 ──────────────────────────────────────────────────
        int GetPort() const;
        int GetSessionCount() const;

    private:
        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };
}
