#pragma once
#include "../../CoreKitTypes.h"
#include "MailMessage.h"

namespace CoreKit
{
    using IMAPAuthCallback = std::function<bool(const std::string& user, const std::string& pass)>;

    /**
     * @brief IMAP4rev1 메일 서버 (RFC 3501).
     *
     * 메일 클라이언트가 서버에 메일을 보관한 채 읽고, 폴더를 관리하고,
     * 여러 기기에서 동기화할 수 있는 프로토콜입니다.
     *
     * 지원 명령: CAPABILITY, LOGIN, LOGOUT, SELECT, EXAMINE, CREATE, DELETE,
     *            RENAME, LIST, LSUB, STATUS, FETCH, STORE, SEARCH, COPY,
     *            CLOSE, EXPUNGE, NOOP, APPEND, UID (prefix)
     *
     * @code
     * IMAPServer server;
     * server.Init();
     * server.SetMailboxPath("./mailbox");
     * server.SetAuthCallback([](auto& u, auto& p) { return u == "admin"; });
     * server.Listen(143);
     * @endcode
     */
    class COREKIT_API IMAPServer : public IModule
    {
    public:
        IMAPServer();
        ~IMAPServer();

        Result<void> Init() override;
        void Shutdown() override;

        // ── 서버 제어 ──────────────────────────────────────────────
        Result<void> Listen(int port = 143, int backlog = 128);
        void Stop();
        bool IsListening() const;

        // ── 설정 ──────────────────────────────────────────────────
        void SetMailboxPath(const std::string& path);
        void SetServerName(const std::string& name);           // 기본: "CoreKit IMAP"
        void SetAuthCallback(IMAPAuthCallback callback);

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
