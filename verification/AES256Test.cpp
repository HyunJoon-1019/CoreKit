#include <gtest/gtest.h>
#include "CoreKit/Utils/AES256Cipher.h"
#include <string>
#include <thread>
#include <vector>

using namespace CoreKit;

TEST(AES256Test, EncryptDecrypt) {
    AES256Cipher cipher;

    // 32-byte key, 16-byte IV
    std::vector<uint8_t> key(32, 0x1A);
    std::vector<uint8_t> iv(16, 0x2B);

    EXPECT_TRUE(cipher.Init(key).IsOK());

    std::string plaintext = "Top secret message for CoreKit test.";
    std::vector<uint8_t> plainData(plaintext.begin(), plaintext.end());

    Result<std::vector<uint8_t>> encrypted = cipher.Encrypt(plainData, iv);
    EXPECT_TRUE(encrypted.IsOK());
    EXPECT_FALSE(encrypted.Value().empty());

    EXPECT_TRUE(cipher.Init(key).IsOK());
    Result<std::vector<uint8_t>> decrypted = cipher.Decrypt(encrypted.Value(), iv);
    EXPECT_TRUE(decrypted.IsOK());

    std::string decryptedText(decrypted.Value().begin(), decrypted.Value().end());
    EXPECT_STREQ(plaintext.c_str(), decryptedText.c_str());
}

// ── AutoIV 기능 테스트 ────────────────────────────────────────────────────

TEST(AES256Test, AutoIV_EncryptDecrypt) {
    AES256Cipher cipher;
    std::vector<uint8_t> key(32, 0xAB);
    EXPECT_TRUE(cipher.Init(key).IsOK());

    std::string plain = "AutoIV round-trip test!";
    std::vector<uint8_t> plainData(plain.begin(), plain.end());

    auto enc = cipher.EncryptAutoIV(plainData);
    EXPECT_TRUE(enc.IsOK());
    // 출력은 최소 16(IV) + 16(최소 암호문 블록) = 32바이트
    EXPECT_GE(enc.Value().size(), static_cast<size_t>(32));

    auto dec = cipher.DecryptAutoIV(enc.Value());
    EXPECT_TRUE(dec.IsOK());

    std::string result(dec.Value().begin(), dec.Value().end());
    EXPECT_EQ(result, plain);
}

TEST(AES256Test, AutoIV_ProducesDifferentCiphertextEachTime) {
    AES256Cipher cipher;
    std::vector<uint8_t> key(32, 0xCD);
    EXPECT_TRUE(cipher.Init(key).IsOK());

    std::vector<uint8_t> plainData = {0x01, 0x02, 0x03, 0x04};

    auto enc1 = cipher.EncryptAutoIV(plainData);
    auto enc2 = cipher.EncryptAutoIV(plainData);
    EXPECT_TRUE(enc1.IsOK());
    EXPECT_TRUE(enc2.IsOK());
    // IV가 매번 달라야 하므로 암호문도 달라야 함
    EXPECT_NE(enc1.Value(), enc2.Value());
}

TEST(AES256Test, AutoIV_ThreadSafety) {
    AES256Cipher cipher;
    std::vector<uint8_t> key(32, 0x77);
    EXPECT_TRUE(cipher.Init(key).IsOK());

    const int THREADS = 8;
    std::vector<std::thread> threads;
    std::atomic<int> failures{0};

    for (int i = 0; i < THREADS; ++i)
    {
        threads.emplace_back([&cipher, &failures, i]() {
            std::string plain = "Thread " + std::to_string(i) + " message";
            std::vector<uint8_t> data(plain.begin(), plain.end());

            auto enc = cipher.EncryptAutoIV(data);
            if (!enc.IsOK()) { ++failures; return; }

            auto dec = cipher.DecryptAutoIV(enc.Value());
            if (!dec.IsOK()) { ++failures; return; }

            std::string result(dec.Value().begin(), dec.Value().end());
            if (result != plain) ++failures;
        });
    }
    for (auto& t : threads) t.join();

    EXPECT_EQ(failures.load(), 0);
}

TEST(AES256Test, AutoIV_ShortInput) {
    AES256Cipher cipher;
    std::vector<uint8_t> key(32, 0x55);
    EXPECT_TRUE(cipher.Init(key).IsOK());

    // 빈 입력도 정상 처리되어야 함
    std::vector<uint8_t> empty;
    auto enc = cipher.EncryptAutoIV(empty);
    EXPECT_TRUE(enc.IsOK());

    auto dec = cipher.DecryptAutoIV(enc.Value());
    EXPECT_TRUE(dec.IsOK());
    EXPECT_TRUE(dec.Value().empty());
}

TEST(AES256Test, AutoIV_TooShortInput_Error) {
    AES256Cipher cipher;
    std::vector<uint8_t> key(32, 0x33);
    EXPECT_TRUE(cipher.Init(key).IsOK());

    // 31바이트: 16(IV) + 15(불완전한 암호문 블록) → 오류여야 함
    std::vector<uint8_t> tooShort(31, 0xFF);
    auto dec = cipher.DecryptAutoIV(tooShort);
    EXPECT_TRUE(dec.IsError());
}
