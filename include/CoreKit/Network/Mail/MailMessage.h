#pragma once
#include "../../CoreKitTypes.h"
#include <string>
#include <vector>

namespace CoreKit
{
    /**
     * @brief 이메일 주소와 표시 이름을 담는 구조체.
     */
    struct COREKIT_API MailAddress
    {
        std::string name;     // 표시 이름 (예: "홍길동"), 생략 가능
        std::string address;  // 이메일 주소 (예: "hong@example.com")

        /// RFC 2822 형식으로 포맷합니다.  "이름" <주소> 또는 <주소>
        std::string ToRFC2822() const;
    };

    /**
     * @brief 이메일 메시지 데이터를 담는 구조체.
     *
     * SMTP 프로토콜과 독립적인 순수 데이터 모델입니다.
     * SMTPClient::Send() 와 SMTPServer::OnMailReceived 콜백에서 공통으로 사용합니다.
     *
     * @code
     * MailMessage msg;
     * msg.from    = {"보내는사람", "sender@example.com"};
     * msg.to      = {{"받는사람", "recv@example.com"}};
     * msg.subject = "테스트 메일";
     * msg.body    = "안녕하세요!";
     * @endcode
     */
    struct COREKIT_API MailMessage
    {
        MailAddress              from;
        std::vector<MailAddress> to;
        std::vector<MailAddress> cc;
        std::string             subject;
        std::string             body;
        bool                    isHTML    = false;
        std::string             date;       // RFC 2822 date, 비어있으면 자동 생성
        std::string             messageId;  // 비어있으면 자동 생성

        /// DATA 명령에 필요한 RFC 2822 포맷 전체 문자열을 생성합니다.
        std::string ToRFC2822() const;

        /// 수신된 원문(raw RFC 2822 텍스트)에서 MailMessage를 파싱합니다.
        static Result<MailMessage> ParseFromRaw(const std::string& raw);
    };
}
