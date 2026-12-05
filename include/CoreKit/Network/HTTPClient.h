#pragma once
#include "../IModule.h"
#include <string>
#include <unordered_map>
#include <functional>
#include <future>

namespace CoreKit
{
    using HTTPHeaders = std::unordered_map<std::string, std::string>;

    /**
     * @brief HTTP/HTTPS 요청·응답을 담는 구조체.
     */
    struct COREKIT_API HTTPResponse
    {
        int         statusCode = 0;
        std::string body;
        HTTPHeaders headers;

        /// statusCode가 200–299 범위인지 빠르게 확인합니다.
        bool ok() const { return statusCode >= 200 && statusCode < 300; }
    };

    /**
     * @brief libcurl 기반 HTTP/HTTPS 클라이언트.
     *
     * 동기(Get/Post/Put/Delete/Patch) 및 비동기(*Async) API를 모두 제공합니다.
     * HTTPS는 libcurl이 링크된 TLS 백엔드(OpenSSL/mbedTLS 등)를 통해 자동 처리됩니다.
     *
     * @code
     * HTTPClient http;
     * http.Init();
     * auto res = http.Get("https://api.example.com/data");
     * if (res.IsOK() && res.Value().ok())
     *     std::cout << res.Value().body;
     * @endcode
     */
    class COREKIT_API HTTPClient : public IModule
    {
    public:
        HTTPClient();
        ~HTTPClient();

        Result<void> Init()     override;
        void Shutdown() override;

        // ── 동기 API ───────────────────────────────────────────────────
        Result<HTTPResponse> Get   (const std::string& url,
                                    const HTTPHeaders& headers = {});
        Result<HTTPResponse> Post  (const std::string& url,
                                    const std::string& body,
                                    const HTTPHeaders& headers = {});
        Result<HTTPResponse> Put   (const std::string& url,
                                    const std::string& body,
                                    const HTTPHeaders& headers = {});
        Result<HTTPResponse> Delete(const std::string& url,
                                    const HTTPHeaders& headers = {});
        Result<HTTPResponse> Patch (const std::string& url,
                                    const std::string& body,
                                    const HTTPHeaders& headers = {});

        // ── 비동기 API (callback, detached thread) ────────────────────
        void GetAsync (const std::string& url,
                       std::function<void(Result<HTTPResponse>)> callback,
                       const HTTPHeaders& headers = {});
        void PostAsync(const std::string& url,
                       const std::string& body,
                       std::function<void(Result<HTTPResponse>)> callback,
                       const HTTPHeaders& headers = {});

        // ── std::future API (블로킹 없이 결과를 나중에 수거) ───────────
        std::future<Result<HTTPResponse>> GetFuture  (const std::string& url,
                                                      const HTTPHeaders& headers = {});
        std::future<Result<HTTPResponse>> PostFuture (const std::string& url,
                                                      const std::string& body,
                                                      const HTTPHeaders& headers = {});
        std::future<Result<HTTPResponse>> PutFuture  (const std::string& url,
                                                      const std::string& body,
                                                      const HTTPHeaders& headers = {});
        std::future<Result<HTTPResponse>> DeleteFuture(const std::string& url,
                                                       const HTTPHeaders& headers = {});
        std::future<Result<HTTPResponse>> PatchFuture(const std::string& url,
                                                      const std::string& body,
                                                      const HTTPHeaders& headers = {});

        // ── 설정 ──────────────────────────────────────────────────────
        void SetTimeout         (uint32_t timeoutMs);        // 기본: 30,000 ms
        void SetConnectTimeout  (uint32_t timeoutMs);        // 기본: 10,000 ms
        void SetVerifyCertificate(bool verify);              // 기본: true
        void SetUserAgent       (const std::string& ua);     // 기본: "CoreKit/1.0"
        void SetDefaultHeader   (const std::string& key, const std::string& value);
        void SetFollowRedirects (bool follow);               // 기본: true
        void SetMaxRedirects    (int max);                   // 기본: 5

    private:
        Result<HTTPResponse> Perform(const std::string& method,
                                     const std::string& url,
                                     const std::string& body,
                                     const HTTPHeaders& extraHeaders);

        struct Impl;
        std::shared_ptr<Impl> m_impl;  // shared_ptr: async 스레드가 Impl 수명을 공유
    };
}
