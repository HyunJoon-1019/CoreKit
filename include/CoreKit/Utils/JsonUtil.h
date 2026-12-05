#pragma once
#include "../CoreKitTypes.h"
#include "Result.h"
#include <string>
#include <vector>
#include <cstdint>
#include <unordered_map>
#include <initializer_list>

namespace CoreKit
{
    /**
     * @brief nlohmann/json 래퍼 유틸리티.
     *
     * JSON 파싱/직렬화, HTTP 응답 파싱, 바이너리 변환을 정적 함수로 제공합니다.
     * nlohmann/json 헤더를 직접 노출하지 않으므로 컴파일 시간을 단축시킵니다.
     *
     * @code
     * auto json = JsonUtil::Stringify({{"key", "value"}});
     * auto parsed = JsonUtil::Parse(jsonStr);
     * std::string val = JsonUtil::GetString(parsed.Value(), "key");
     * @endcode
     */
    class COREKIT_API JsonUtil
    {
    public:
        /// @brief 키-값 맵을 JSON 문자열로 직렬화합니다.
        static std::string Stringify(
            const std::unordered_map<std::string, std::string>& kv,
            bool pretty = false);

        /// @brief JSON 문자열을 파싱하여 키-값 맵으로 반환합니다.
        /// @return 최상위가 객체가 아닌 경우 오류를 반환합니다.
        static Result<std::unordered_map<std::string, std::string>> ParseFlat(
            const std::string& json);

        /// @brief JSON 문자열의 유효성을 검사합니다.
        static bool IsValid(const std::string& json);

        /// @brief JSON 문자열에서 특정 키의 문자열 값을 읽습니다.
        /// @return 키 부재 또는 타입 불일치 시 오류를 반환합니다.
        static Result<std::string> GetString(const std::string& json,
                                             const std::string& key);

        /// @brief JSON 문자열에서 특정 키의 정수 값을 읽습니다.
        static Result<int64_t> GetInt(const std::string& json,
                                      const std::string& key);

        /// @brief JSON 문자열에서 특정 키의 불리언 값을 읽습니다.
        static Result<bool> GetBool(const std::string& json,
                                    const std::string& key);

        /// @brief HTTP 응답 바디(JSON)에서 오류 메시지를 추출합니다.
        /// "error", "message", "msg" 키를 순서대로 탐색합니다.
        static std::string ParseErrorMessage(const std::string& json,
                                             const std::string& fallback = "Unknown error");

        /// @brief 중첩 JSON에서 점(.) 구분 경로로 문자열 값을 읽습니다.
        /// @param path  {"outer", "inner", "key"} 형식의 키 경로
        /// @return 경로 탐색 실패 또는 타입 불일치 시 오류를 반환합니다.
        static Result<std::string> GetNestedString(const std::string& json,
                                                    std::initializer_list<std::string> path);

        /// @brief JSON 문자열을 UTF-8 바이트 벡터로 변환합니다.
        static std::vector<uint8_t> ToBytes(const std::string& json);

        /// @brief UTF-8 바이트 벡터를 JSON 문자열로 변환합니다.
        static std::string FromBytes(const std::vector<uint8_t>& bytes);
    };
}
