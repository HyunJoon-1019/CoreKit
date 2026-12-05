#pragma once

#include <variant>
#include <string>
#include <cassert>
#include <type_traits>

namespace CoreKit
{
    // ErrorCode is defined in CoreKitTypes.h, but Result.h must be self-contained,
    // so we store as int and cast as needed.

    template <typename T>
    class Result
    {
    private:
        std::variant<T, std::string> m_data;
        int m_code = 0; // ErrorCode::None

    public:
        // Success constructors
        Result(const T& value) : m_data(value) {}
        Result(T&& value) : m_data(std::move(value)) {}

        // Failure - error message only
        Result(const char* errorMsg)
            : m_data(std::string(errorMsg)), m_code(1) {}  // ErrorCode::Unknown
        Result(const std::string& errorMsg)
            : m_data(errorMsg), m_code(1) {}
        Result(std::string&& errorMsg)
            : m_data(std::move(errorMsg)), m_code(1) {}

        // Failure - code + message
        template<typename E,
                 typename = std::enable_if_t<std::is_enum_v<E>>>
        Result(E code, const std::string& errorMsg)
            : m_data(errorMsg), m_code(static_cast<int>(code)) {}

        template<typename E,
                 typename = std::enable_if_t<std::is_enum_v<E>>>
        Result(E code, std::string&& errorMsg)
            : m_data(std::move(errorMsg)), m_code(static_cast<int>(code)) {}

        // State query
        bool IsOK()    const noexcept { return m_data.index() == 0; }
        bool IsError() const noexcept { return m_data.index() == 1; }
        operator bool() const noexcept { return IsOK(); }

        // Error code - meaningful only when IsError() is true
        // Cast to ErrorCode: auto c = static_cast<ErrorCode>(r.Code());
        [[nodiscard]] int Code() const noexcept { return m_code; }

        // Value access - call only when IsOK() == true
        [[nodiscard]] const T& Value() const noexcept
        {
            assert(IsOK() && "Result::Value() called on an Error result");
            return std::get<0>(m_data);
        }
        [[nodiscard]] T& Value() noexcept
        {
            assert(IsOK() && "Result::Value() called on an Error result");
            return std::get<0>(m_data);
        }

        // Error message access - call only when IsError() == true
        [[nodiscard]] const std::string& Error() const noexcept
        {
            assert(IsError() && "Result::Error() called on an OK result");
            return std::get<1>(m_data);
        }

        // Value or default
        T ValueOr(const T& defaultValue) const
        {
            if (IsOK()) return std::get<0>(m_data);
            return defaultValue;
        }

        /**
         * @brief 성공 시 f(value)를 호출해 Result<U>를 반환합니다. 실패 시 오류를 전파합니다.
         *
         * @code
         * Result<int> parse(const std::string& s);
         * Result<double> toDouble(int n);
         *
         * auto r = parse("42").AndThen(toDouble);
         * @endcode
         */
        template<typename F,
                 typename R = std::invoke_result_t<F, const T&>>
        R AndThen(F&& f) const
        {
            if (IsError()) return R(Error());
            return f(Value());
        }

        /**
         * @brief 성공 값을 U로 변환합니다. 실패 시 오류를 전파합니다.
         *
         * @code
         * Result<std::string> r = someResult.Map([](int n){ return std::to_string(n); });
         * @endcode
         */
        template<typename F,
                 typename U = std::invoke_result_t<F, const T&>>
        Result<U> Map(F&& f) const
        {
            if (IsError()) return Result<U>(Error());
            return Result<U>(f(Value()));
        }
    };

    // ── Result<std::string> specialization ─────────────────────────────────
    // When T=std::string, variant<string,string> makes it impossible to
    // distinguish OK vs Error by index. Use a bool flag instead.
    template <>
    class Result<std::string>
    {
    private:
        std::string m_data;
        int         m_code = 0;
        bool        m_isOK = true;

        Result(bool ok, std::string data, int code)
            : m_data(std::move(data)), m_code(code), m_isOK(ok) {}

    public:
        // Success - static factory
        static Result<std::string> MakeOK(const std::string& value)
        {
            return Result<std::string>(true, value, 0);
        }
        static Result<std::string> MakeOK(std::string&& value)
        {
            return Result<std::string>(true, std::move(value), 0);
        }

        // Failure
        Result(const char* errorMsg)
            : m_data(errorMsg), m_code(1), m_isOK(false) {}
        Result(const std::string& errorMsg)
            : m_data(errorMsg), m_code(1), m_isOK(false) {}
        Result(std::string&& errorMsg)
            : m_data(std::move(errorMsg)), m_code(1), m_isOK(false) {}

        template<typename E,
                 typename = std::enable_if_t<std::is_enum_v<E>>>
        Result(E code, const std::string& errorMsg)
            : m_data(errorMsg), m_code(static_cast<int>(code)), m_isOK(false) {}

        template<typename E,
                 typename = std::enable_if_t<std::is_enum_v<E>>>
        Result(E code, std::string&& errorMsg)
            : m_data(std::move(errorMsg)), m_code(static_cast<int>(code)), m_isOK(false) {}

        bool IsOK()    const noexcept { return m_isOK; }
        bool IsError() const noexcept { return !m_isOK; }
        operator bool() const noexcept { return m_isOK; }

        [[nodiscard]] int Code() const noexcept { return m_code; }

        [[nodiscard]] const std::string& Value() const noexcept
        {
            assert(m_isOK && "Result::Value() called on an Error result");
            return m_data;
        }
        [[nodiscard]] std::string& Value() noexcept
        {
            assert(m_isOK && "Result::Value() called on an Error result");
            return m_data;
        }

        [[nodiscard]] const std::string& Error() const noexcept
        {
            assert(!m_isOK && "Result::Error() called on an OK result");
            return m_data;
        }

        std::string ValueOr(const std::string& defaultValue) const
        {
            return m_isOK ? m_data : defaultValue;
        }

        template<typename F,
                 typename R = std::invoke_result_t<F, const std::string&>>
        R AndThen(F&& f) const
        {
            if (IsError()) return R(Error());
            return f(Value());
        }

        template<typename F,
                 typename U = std::invoke_result_t<F, const std::string&>>
        Result<U> Map(F&& f) const
        {
            if (IsError()) return Result<U>(Error());
            return Result<U>(f(Value()));
        }
    };

    // ── void specialization ────────────────────────────────────────────────
    template <>
    class Result<void>
    {
    private:
        std::variant<bool, std::string> m_data;
        int m_code = 0;

    public:
        Result() : m_data(true) {}

        Result(const char* errorMsg)
            : m_data(std::string(errorMsg)), m_code(1) {}
        Result(const std::string& errorMsg)
            : m_data(errorMsg), m_code(1) {}
        Result(std::string&& errorMsg)
            : m_data(std::move(errorMsg)), m_code(1) {}

        template<typename E,
                 typename = std::enable_if_t<std::is_enum_v<E>>>
        Result(E code, const std::string& errorMsg)
            : m_data(errorMsg), m_code(static_cast<int>(code)) {}

        template<typename E,
                 typename = std::enable_if_t<std::is_enum_v<E>>>
        Result(E code, std::string&& errorMsg)
            : m_data(std::move(errorMsg)), m_code(static_cast<int>(code)) {}

        bool IsOK()    const noexcept { return m_data.index() == 0; }
        bool IsError() const noexcept { return m_data.index() == 1; }
        operator bool() const noexcept { return IsOK(); }

        [[nodiscard]] int Code() const noexcept { return m_code; }

        [[nodiscard]] const std::string& Error() const noexcept
        {
            assert(IsError() && "Result::Error() called on an OK result");
            return std::get<1>(m_data);
        }

        static Result<void> Success() { return Result<void>(); }

        /**
         * @brief 성공 시 f()를 호출해 Result<U>를 반환합니다. 실패 시 오류를 전파합니다.
         *
         * @code
         * Result<void> validate();
         * Result<Data> load();
         *
         * auto r = validate().AndThen(load);
         * @endcode
         */
        template<typename F,
                 typename R = std::invoke_result_t<F>>
        R AndThen(F&& f) const
        {
            if (IsError()) return R(Error());
            return f();
        }
    };
}
