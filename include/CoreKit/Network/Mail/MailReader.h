#pragma once
#include "../../CoreKitTypes.h"
#include "MailMessage.h"

namespace CoreKit
{
    /// 감지된 메일 프로토콜
    enum class MailProtocol { Unknown, POP3, IMAP };

    /// 메일 요약 정보 (목록 조회용)
    struct COREKIT_API MailSummary
    {
        int         index  = 0;
        size_t      size   = 0;
        std::string uid;
        std::string subject;
        std::string from;
        std::string date;
    };

    /**
     * @brief 프로토콜 자동 감지 메일 읽기 클라이언트.
     *
     * 서버에 접속하면 greeting을 분석하여 POP3인지 IMAP인지 자동으로 판별하고,
     * 통합 API를 통해 메일을 조회/다운로드/삭제할 수 있습니다.
     *
     * - POP3 greeting: "+OK ..."
     * - IMAP greeting: "* OK ..."
     *
     * @code
     * MailReader reader;
     * reader.Init();
     * reader.Connect("mail.example.com", 110);
     * // 자동으로 POP3 감지됨
     * reader.Login("user", "password");
     * auto mails = reader.ListMails();
     * auto msg   = reader.FetchMail(1);
     * reader.Disconnect();
     * @endcode
     */
    class COREKIT_API MailReader : public IModule
    {
    public:
        MailReader();
        ~MailReader();

        Result<void> Init() override;
        void Shutdown() override;

        // ── 연결 (프로토콜 자동 감지) ──────────────────────────────
        Result<void> Connect(const std::string& host, int port);
        void Disconnect();
        bool IsConnected() const;
        MailProtocol GetDetectedProtocol() const;

        // ── 보안 ──────────────────────────────────────────────────
        void SetSecurityMode(SecurityMode mode);
        void SetVerifyCertificate(bool verify);

        // ── 인증 ──────────────────────────────────────────────────
        Result<void> Login(const std::string& user, const std::string& password);

        // ── 통합 메일 조작 API ────────────────────────────────────
        /// 메일함의 메일 수와 총 크기를 반환합니다.
        Result<std::pair<int, size_t>> GetStatus();

        /// 메일 목록(요약 정보)을 반환합니다.
        Result<std::vector<MailSummary>> ListMails();

        /// 특정 메일을 가져옵니다 (1-based index).
        Result<MailMessage> FetchMail(int index);

        /// 특정 메일의 헤더만 가져옵니다 (1-based index).
        Result<MailMessage> FetchHeader(int index);

        /// 메일을 삭제 표시합니다 (POP3: DELE, IMAP: \Deleted flag).
        Result<void> DeleteMail(int index);

        // ── IMAP 전용 (POP3에서 호출 시 NotSupported 에러) ────────
        /// 메일함(폴더) 목록을 가져옵니다.
        Result<std::vector<std::string>> ListFolders();

        /// 특정 메일함을 선택합니다. 기본: "INBOX"
        Result<void> SelectFolder(const std::string& folder);

        /// 제목/본문/발신자 등으로 메일을 검색합니다.
        Result<std::vector<int>> SearchMails(const std::string& criteria);

        // ── 설정 ──────────────────────────────────────────────────
        void SetTimeout(uint32_t timeoutMs);
        void SetOnError(ErrorCallback callback);

    private:
        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };
}
