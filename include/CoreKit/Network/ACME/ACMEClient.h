#pragma once
#include "../../CoreKitTypes.h"
#include <string>
#include <vector>
#include <functional>
#include <memory>

namespace CoreKit
{
    /// ACME 계정 정보
    struct COREKIT_API ACMEAccount
    {
        std::string accountURL;    // 등록 후 부여되는 계정 URL
        std::string privateKeyPEM; // 계정 개인키 (PEM)
        std::string email;
    };

    /// 인증서 정보
    struct COREKIT_API ACMECertificate
    {
        std::string certPEM;       // 인증서 체인 (PEM)
        std::string privateKeyPEM; // 도메인 개인키 (PEM)
        std::string domain;
        std::string expiresAt;     // 만료 시각 (ISO 8601)
        bool        isValid = false;
    };

    /// ACME 챌린지 타입
    enum class ACMEChallengeType
    {
        HTTP01,     // HTTP-01: /.well-known/acme-challenge/{token} 에 응답
        DNS01,      // DNS-01: _acme-challenge TXT 레코드 설정
    };

    /// ACME 챌린지 콜백 (DNS-01 방식에서 사용자가 TXT 레코드를 설정해야 할 때)
    /// @param domain    챌린지 대상 도메인
    /// @param token     챌린지 토큰
    /// @param keyAuth   키 인증 값 (HTTP-01) 또는 TXT 레코드 값 (DNS-01)
    using ACMEChallengeCallback = std::function<void(const std::string& domain,
                                                      const std::string& token,
                                                      const std::string& keyAuth)>;

    /**
     * @brief Let's Encrypt ACME v2 클라이언트 (RFC 8555).
     *
     * 무료 TLS 인증서를 자동으로 발급/갱신합니다.
     * HTTP-01 챌린지는 내장 HTTPServer로 자동 처리하며,
     * DNS-01 챌린지는 콜백을 통해 사용자에게 TXT 레코드 설정을 요청합니다.
     *
     * @code
     * ACMEClient acme;
     * acme.Init();
     * acme.SetDirectoryURL("https://acme-v02.api.letsencrypt.org/directory");
     * acme.RegisterAccount("user@example.com");
     * auto cert = acme.ObtainCertificate("myserver.duckdns.org");
     * if (cert.IsOK())
     *     SaveToFile(cert.Value().certPEM, "cert.pem");
     * @endcode
     */
    class COREKIT_API ACMEClient : public IModule
    {
    public:
        ACMEClient();
        ~ACMEClient();

        Result<void> Init()     override;
        void         Shutdown() override;

        // ── ACME 디렉토리 ──────────────────────────────────────────────

        /// ACME 디렉토리 URL 설정
        /// 기본: https://acme-v02.api.letsencrypt.org/directory (프로덕션)
        /// 테스트: https://acme-staging-v02.api.letsencrypt.org/directory
        void SetDirectoryURL(const std::string& url);

        // ── 계정 관리 ──────────────────────────────────────────────────

        /// 새 계정 등록 (ToS 자동 동의)
        Result<ACMEAccount> RegisterAccount(const std::string& email);

        /// 기존 계정 로드 (이전에 저장한 계정키)
        Result<void> LoadAccount(const ACMEAccount& account);

        // ── 인증서 발급 ────────────────────────────────────────────────

        /// 챌린지 타입 설정 (기본: HTTP01)
        void SetChallengeType(ACMEChallengeType type);

        /// HTTP-01 챌린지용 포트 설정 (기본: 80)
        /// 내부에서 HTTPServer를 임시로 Listen하여 챌린지 응답
        void SetHTTPChallengePort(uint16_t port);

        /// DNS-01 챌린지 콜백 설정
        void SetDNSChallengeCallback(ACMEChallengeCallback callback);

        /// 인증서 발급 (동기)
        Result<ACMECertificate> ObtainCertificate(const std::string& domain);

        /// 인증서 발급 (비동기)
        void ObtainCertificateAsync(const std::string& domain,
                                    std::function<void(Result<ACMECertificate>)> callback);

        // ── 인증서 갱신 ────────────────────────────────────────────────

        /// 인증서 갱신 (만료 30일 전 자동 갱신)
        Result<ACMECertificate> RenewCertificate(const std::string& domain);

        /// 자동 갱신 스케줄 시작 (매일 체크, 만료 30일 전 갱신)
        Result<void> EnableAutoRenew(const std::string& domain,
                                     const std::string& certDir);

        /// 자동 갱신 중지
        void DisableAutoRenew();

        // ── 유틸 ──────────────────────────────────────────────────────

        /// PEM 인증서의 만료 시각 파싱
        static Result<std::string> GetCertExpiry(const std::string& certPEM);

        /// PEM 인증서가 N일 이내 만료되는지 확인
        static bool IsCertExpiringSoon(const std::string& certPEM, int days = 30);

    private:
        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };
}
