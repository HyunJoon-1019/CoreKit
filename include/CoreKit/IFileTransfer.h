#pragma once
#include "CoreKitTypes.h"
#include <thread>
#include <functional>

namespace CoreKit
{
    class COREKIT_API IFileTransfer : public IModule
    {
    public:
        using IModule::Init;
        using IModule::Shutdown;

        virtual Result<void> Connect(const std::string& host, int port,
                                     const std::string& user,
                                     const std::string& password) = 0;
        virtual void Disconnect() = 0;
        virtual bool IsConnected() const = 0;

        virtual Result<void> Upload(const std::string& localPath,
                                    const std::string& remotePath) = 0;
        virtual Result<void> Download(const std::string& remotePath,
                                      const std::string& localPath) = 0;
        virtual Result<FileInfoList> ListDirectory(const std::string& remotePath) = 0;
        virtual Result<FileInfo> GetFileInfo(const std::string& remotePath) = 0;

        virtual void SetProgressCallback(ProgressCallback callback) = 0;

        // ---- C++11 Callback Async API 래핑 (논블로킹 확보) --------------------------------------------
        virtual void UploadAsync(const std::string& localPath, const std::string& remotePath, std::function<void(Result<void>)> callback) = 0;

        virtual void DownloadAsync(const std::string& remotePath, const std::string& localPath, std::function<void(Result<void>)> callback) = 0;
    };
}
