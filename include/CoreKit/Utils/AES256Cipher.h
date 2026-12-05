#pragma once
#include "../CoreKitTypes.h"
#include "Result.h"
#include <vector>
#include <string>

namespace CoreKit
{
    /**
     * @brief MbedTLS 기반의 초경량 순수 오프라인 AES-256 Symmetric 암복호화 유틸리티.
     * 네트워크 통신(TCP Payload) 전송 직전 데이터를 감싸거나(Encrypt), 
     * 수신 받은 데이터를 즉각 해제(Decrypt)할 때 의존성 없는 최고의 보안 구조를 제공합니다.
     */
    class COREKIT_API AES256Cipher
    {
    public:
        AES256Cipher();
        ~AES256Cipher();

        /**
         * @brief 32-byte(256-bit) 암호키를 초기화합니다.
         */
        Result<void> Init(const std::vector<uint8_t>& key);

        /**
         * @brief 평문(Plaintext) 버퍼를 입력받아 AES-256-CBC 암호문으로 치환합니다.
         * PKCS#7 패딩이 자동으로 적용됩니다.
         * @warning 매 Encrypt 마다 새 IV(Initialization Vector)를 주입해야 안전합니다.
         *          IV 관리가 번거로울 경우 EncryptAutoIV / DecryptAutoIV 사용을 권장합니다.
         */
        Result<std::vector<uint8_t>> Encrypt(const std::vector<uint8_t>& plaintext, const std::vector<uint8_t>& iv);

        /**
         * @brief 암호문(Ciphertext) 버퍼를 입력받아 원래 평문으로 되돌립니다.
         */
        Result<std::vector<uint8_t>> Decrypt(const std::vector<uint8_t>& ciphertext, const std::vector<uint8_t>& iv);

        /**
         * @brief IV를 내부 CSPRNG로 자동 생성해 암호화합니다.
         * 반환값 형식: [ 16바이트 IV ][ 암호문 ]
         * DecryptAutoIV 와 쌍으로 사용하면 IV를 직접 관리할 필요가 없습니다.
         */
        Result<std::vector<uint8_t>> EncryptAutoIV(const std::vector<uint8_t>& plaintext);

        /**
         * @brief EncryptAutoIV 로 생성된 버퍼를 복호화합니다.
         * 입력 형식: [ 16바이트 IV ][ 암호문 ] — 앞 16바이트를 IV로 자동 추출합니다.
         */
        Result<std::vector<uint8_t>> DecryptAutoIV(const std::vector<uint8_t>& ivCiphertext);

    private:
        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };
}
