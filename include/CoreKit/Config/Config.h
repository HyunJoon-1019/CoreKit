#pragma once
#include "../CoreKitTypes.h"
#include <vector>
#include <cstdint>

namespace CoreKit
{
    class COREKIT_API Config : public IModule
    {
    public:
        Config();
        ~Config();

        Result<void> Init()     override;
        void Shutdown() override;

        Result<void> Load(const std::string& filePath, ConfigFormat format = ConfigFormat::INI);
        Result<void> Save(const std::string& filePath = "");

        std::string  GetString(const std::string& section, const std::string& key,
                               const std::string& defaultValue = "")  const;
        int          GetInt   (const std::string& section, const std::string& key,
                               int defaultValue = 0)                     const;
        double       GetDouble(const std::string& section, const std::string& key,
                               double defaultValue = 0.0)                const;
        bool         GetBool  (const std::string& section, const std::string& key,
                               bool defaultValue = false)                 const;

        void Set(const std::string& section, const std::string& key,
                 const std::string& value);

        void SetOnChange(ConfigChangeCallback callback);

        /**
         * @brief 민감한 값의 암·복호화에 사용할 AES-256 키를 설정합니다.
         *
         * 키 설정 후 SetEncrypted()로 저장된 값은 파일에 Base64-AES256 형태로 기록되고,
         * GetString()으로 읽을 때 자동으로 복호화됩니다.
         * @param key 32바이트 AES-256 키
         */
        void SetEncryptionKey(const std::vector<uint8_t>& key);

        /**
         * @brief 값을 암호화하여 저장합니다.
         *
         * SetEncryptionKey() 호출 없이 사용하면 일반 텍스트로 저장됩니다.
         */
        void SetEncrypted(const std::string& section, const std::string& key,
                          const std::string& value);

        /**
         * @brief 파일 감시(Hot-reload) 활성화/비활성화.
         * 활성화되면 파일이 외부에서 변경될 때 Load()가 자동 호출되고
         * 변경된 key 마다 SetOnChange 콜백이 발화됩니다.
         * @note Load()로 파일을 이미 로드한 후 호출해야 합니다.
         */
        void EnableWatcher(bool enable = true);

    private:
        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };
}
