#pragma once
#include "../IFileTransfer.h"

namespace CoreKit
{
    class COREKIT_API FTPClient : public IFileTransfer
    {
    public:
        FTPClient();
        ~FTPClient();

        Result<void> Init() override;
        void Shutdown() override;

        Result<void> Connect(const std::string& host, int port,
                             const std::string& user, const std::string& password) override;
        void Disconnect() override;
        bool IsConnected() const override;

        Result<void> Upload(const std::string& localPath, const std::string& remotePath) override;
        Result<void> Download(const std::string& remotePath, const std::string& localPath) override;

        Result<FileInfoList> ListDirectory(const std::string& remotePath) override;
        Result<FileInfo>     GetFileInfo(const std::string& remotePath) override;

        void UploadAsync(const std::string& localPath, const std::string& remotePath, std::function<void(Result<void>)> callback) override;
        void DownloadAsync(const std::string& remotePath, const std::string& localPath, std::function<void(Result<void>)> callback) override;

        void SetProgressCallback(ProgressCallback callback) override;

        // FTP 전용
        void SetPassiveMode(bool passive); // 기본: true (PASV)

    private:
        struct Impl;
        std::shared_ptr<Impl> m_impl;
    };
}
