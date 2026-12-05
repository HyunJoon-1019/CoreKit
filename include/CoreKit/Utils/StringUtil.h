#pragma once
#include <string>
#include "../CoreKitTypes.h"

namespace CoreKit
{
    namespace StringUtil
    {
        COREKIT_API std::string  ToUtf8(const std::wstring& ws);
        COREKIT_API std::wstring FromUtf8(const std::string& s);

        COREKIT_API std::vector<std::string> Split(const std::string& str, const std::string& delim);
        COREKIT_API std::string Trim(const std::string& str);
        COREKIT_API std::string ToLower(const std::string& str);
        COREKIT_API std::string ToUpper(const std::string& str);
    }
}
