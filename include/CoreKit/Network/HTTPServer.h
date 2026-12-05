#pragma once
#include "../CoreKitTypes.h"
#include <string>
#include <unordered_map>
#include <functional>
#include <cstdint>

namespace CoreKit
{
    using HTTPHeaders = std::unordered_map<std::string, std::string>;

    /**
     * @brief 수신된 HTTP 요청을 나타내는 구조체.
     */
    struct HTTPRequest
    {
        std::string method;       // GET, POST, PUT, DELETE, ...
        std::string path;         // /api/data
        std::string queryString;  // ?key=value (raw)
        std::string httpVersion;  // HTTP/1.1
        HTTPHeaders headers;
        std::string body;

        /// 특정 헤더 값을 반환합니다 (없으면 빈 문자열).
        std::string GetHeader(const std::string& key) const;
        /// Content-Type 헤더를 반환합니다.
        std::string ContentType() const;
    };

    /**
     * @brief HTTP 응답 빌더.
     */
    struct HTTPServerResponse
    {
        int         statusCode = 200;
        HTTPHeaders headers;
        std::string body;

        /// Content-Type을 설정합니다.
        HTTPServerResponse& SetContentType(const std::string& ct);
        /// 바디를 설정합니다.
        HTTPServerResponse& SetBody(const std::string& b);
        /// 바디를 설정합니다 (move).
        HTTPServerResponse& SetBody(std::string&& b);
        /// 상태 코드를 설정합니다.
        HTTPServerResponse& SetStatus(int code);
        /// 헤더를 추가합니다.
        HTTPServerResponse& SetHeader(const std::string& key, const std::string& value);

        /// 일반 텍스트 응답 (200)
        static HTTPServerResponse Text(const std::string& text);
        /// HTML 응답 (200)
        static HTTPServerResponse Html(const std::string& html);
        /// JSON 응답 (200)
        static HTTPServerResponse Json(const std::string& json);
        /// 리다이렉트 (302)
        static HTTPServerResponse Redirect(const std::string& url);
        /// 에러 응답
        static HTTPServerResponse Error(int code, const std::string& message = "");
        /// 404 Not Found
        static HTTPServerResponse NotFound();
    };

    /**
     * @brief 라우트 핸들러 콜백.
     * @param request  수신된 HTTP 요청
     * @return         응답 객체
     */
    using HTTPHandler = std::function<HTTPServerResponse(const HTTPRequest& request)>;

    /**
     * @brief TCP 소켓 기반 HTTP/1.1 서버.
     *
     * CoreKit IModule 패턴을 따르는 경량 HTTP 서버입니다.
     * 라우트 등록 → Listen → 콜백 방식으로 동작합니다.
     *
     * @code
     * HTTPServer srv;
     * srv.Init();
     * srv.Get("/", [](const HTTPRequest&) {
     *     return HTTPServerResponse::Html("<h1>Hello</h1>");
     * });
     * srv.Get("/api/status", [](const HTTPRequest&) {
     *     return HTTPServerResponse::Json(R"({"ok":true})");
     * });
     * srv.Listen(8080);
     * @endcode
     */
    class COREKIT_API HTTPServer : public IModule
    {
    public:
        HTTPServer();
        ~HTTPServer();

        Result<void> Init()     override;
        void Shutdown() override;

        /**
         * @brief 지정 포트에서 HTTP 연결 수락을 시작합니다.
         * @param port  수신 포트
         */
        Result<void> Listen(uint16_t port);

        /**
         * @brief TLS/SSL을 사용하여 HTTPS 연결 수락을 시작합니다.
         * @param port      수신 포트
         * @param certPath  PEM 인증서 파일 경로
         * @param keyPath   PEM 개인키 파일 경로
         */
        Result<void> ListenTLS(uint16_t port,
                               const std::string& certPath,
                               const std::string& keyPath);

        void Stop();
        bool IsListening() const;

        /// @brief TLS 모드로 실행 중인지 반환합니다.
        bool IsTLS() const;

        /// @brief 실제 바인딩된 포트를 반환합니다.
        uint16_t GetPort() const;

        // ── 라우트 등록 ──────────────────────────────────────────────
        /// @brief GET 메서드 라우트를 등록합니다.
        void Get(const std::string& path, HTTPHandler handler);
        /// @brief POST 메서드 라우트를 등록합니다.
        void Post(const std::string& path, HTTPHandler handler);
        /// @brief PUT 메서드 라우트를 등록합니다.
        void Put(const std::string& path, HTTPHandler handler);
        /// @brief DELETE 메서드 라우트를 등록합니다.
        void Delete(const std::string& path, HTTPHandler handler);

        /// @brief 모든 메서드에 매칭되는 라우트를 등록합니다.
        void Route(const std::string& method, const std::string& path, HTTPHandler handler);

        /// @brief 정적 파일을 제공합니다. (지정 경로 하위 파일들)
        void ServeStatic(const std::string& urlPrefix, const std::string& dirPath);

        /// @brief 404 Not Found 시 호출되는 기본 핸들러를 설정합니다.
        void SetNotFoundHandler(HTTPHandler handler);

        /// @brief 에러 발생 시 콜백
        void SetOnError(std::function<void(const std::string& error)> cb);

        /// @brief 요청 수신 시 콜백 (로깅 용도)
        void SetOnRequest(std::function<void(const std::string& method,
                                              const std::string& path,
                                              int statusCode)> cb);

        // ── 세션 정보 ────────────────────────────────────────────────
        int GetActiveConnections() const;

        // ── CORS ─────────────────────────────────────────────────────
        /// @brief CORS를 활성화합니다 (Access-Control-Allow-Origin).
        void EnableCORS(const std::string& origin = "*");

    private:
        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };
}
