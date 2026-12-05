#pragma once
#include "../../IModule.h"
#include "../../Utils/Result.h"
#include "../../CoreKitTypes.h"
#include <string>
#include <memory>
#include <cstdint>
#include <vector>
#include <future>
#include <functional>
namespace CoreKit
{
    class COREKIT_API TCPSession
    {
    public:
        virtual ~TCPSession() = default;

        virtual Result<void> Send(const BYTE* data, size_t size) = 0;
        virtual void Disconnect() = 0;
        virtual void ProcessRecv(const BYTE* data, size_t size) = 0;
        virtual void SetDecryptedCallback(std::function<void(const BYTE*, size_t)> cb) = 0;

        // ---- C++17 Async API 래핑 --------------------------------------------
        std::future<Result<void>> SendAsync(const BYTE* data, size_t size)
        {
            std::vector<BYTE> dataCopy(data, data + size);
            return std::async(std::launch::async, [this, dataCopy = std::move(dataCopy)]() {
                return this->Send(dataCopy.data(), dataCopy.size());
            });
        }

        virtual std::string  GetRemoteIP  () const = 0;
        virtual int          GetRemotePort() const = 0;
        virtual uint64_t     GetSessionID () const = 0;
        virtual bool         IsConnected  () const = 0;
    };
}
