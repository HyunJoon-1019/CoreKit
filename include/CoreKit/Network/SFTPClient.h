#pragma once
#include "../IFileTransfer.h"

namespace CoreKit
{
    class COREKIT_API SFTPClient : public IFileTransfer
    {
    public:
        SFTPClient();
        ~SFTPClient();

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

        // SFTP 전용: 키 기반 인증
        Result<void> ConnectWithKey(const std::string& host, int port,
                                    const std::string& user,
                                    const std::string& privateKeyPath,
                                    const std::string& passphrase = "");

    private:
        struct Impl;
        std::shared_ptr<Impl> m_impl;
    };
}
