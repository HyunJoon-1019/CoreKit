#pragma once
#include "../CoreKitTypes.h"
#include <functional>
#include <unordered_map>
#include <vector>
#include <mutex>
#include <typeindex>
#include <memory>
#include <atomic>

namespace CoreKit
{
    /**
     * @brief 타입 안전 인프로세스 Pub-Sub Event Bus.
     *
     * 모듈 간 직접 참조 없이 이벤트로 통신합니다.
     * Subscribe<T>() 로 구독하고 Publish<T>() 로 발행합니다.
     * 구독 핸들러는 Publish 호출 스레드에서 동기적으로 실행됩니다.
     *
     * @code
     * struct NetworkEvent { std::string type; uint64_t sessionId; };
     *
     * EventBus bus;
     *
     * // 구독
     * auto id = bus.Subscribe<NetworkEvent>([](const NetworkEvent& e) {
     *     std::cout << e.type << " session=" << e.sessionId << "\n";
     * });
     *
     * // 발행
     * bus.Publish(NetworkEvent{"connected", 42});
     *
     * // 구독 해제
     * bus.Unsubscribe<NetworkEvent>(id);
     * @endcode
     */
    class COREKIT_API EventBus
    {
    public:
        EventBus()  = default;
        ~EventBus() = default;

        EventBus(const EventBus&)            = delete;
        EventBus& operator=(const EventBus&) = delete;

        using SubscriptionID = uint32_t;

        /**
         * @brief 이벤트 타입 T에 대한 핸들러를 등록합니다.
         * @return 구독 ID (Unsubscribe에 사용)
         */
        template<typename T>
        SubscriptionID Subscribe(std::function<void(const T&)> handler)
        {
            auto key = std::type_index(typeid(T));
            SubscriptionID id = ++m_nextId;

            std::lock_guard<std::mutex> lk(m_mutex);
            m_handlers[key].emplace_back(id,
                std::make_shared<HandlerWrapper<T>>(std::move(handler)));
            return id;
        }

        /**
         * @brief 구독을 해제합니다.
         */
        template<typename T>
        void Unsubscribe(SubscriptionID id)
        {
            auto key = std::type_index(typeid(T));
            std::lock_guard<std::mutex> lk(m_mutex);
            auto it = m_handlers.find(key);
            if (it == m_handlers.end()) return;
            auto& vec = it->second;
            vec.erase(std::remove_if(vec.begin(), vec.end(),
                [id](const Entry& e) { return e.id == id; }), vec.end());
            if (vec.empty()) m_handlers.erase(it);
        }

        /**
         * @brief 이벤트를 모든 구독자에게 동기적으로 발행합니다.
         * 핸들러 예외는 포착되어 다음 핸들러 실행을 방해하지 않습니다.
         */
        template<typename T>
        void Publish(const T& event)
        {
            auto key = std::type_index(typeid(T));

            // 핸들러 목록을 복사해 잠금 밖에서 실행 (핸들러 내 Subscribe/Unsubscribe 허용)
            std::vector<Entry> snapshot;
            {
                std::lock_guard<std::mutex> lk(m_mutex);
                auto it = m_handlers.find(key);
                if (it != m_handlers.end()) snapshot = it->second;
            }

            for (const auto& entry : snapshot)
            {
                try
                {
                    auto* wrapper = static_cast<HandlerWrapper<T>*>(entry.handler.get());
                    wrapper->fn(event);
                }
                catch (...) {}
            }
        }

        /// @brief 특정 이벤트 타입의 구독자 수를 반환합니다.
        template<typename T>
        size_t SubscriberCount() const
        {
            auto key = std::type_index(typeid(T));
            std::lock_guard<std::mutex> lk(m_mutex);
            auto it = m_handlers.find(key);
            return (it != m_handlers.end()) ? it->second.size() : 0;
        }

        /// @brief 모든 구독을 해제합니다.
        void Clear()
        {
            std::lock_guard<std::mutex> lk(m_mutex);
            m_handlers.clear();
        }

    private:
        struct IHandlerBase { virtual ~IHandlerBase() = default; };

        template<typename T>
        struct HandlerWrapper : IHandlerBase
        {
            std::function<void(const T&)> fn;
            explicit HandlerWrapper(std::function<void(const T&)> f) : fn(std::move(f)) {}
        };

        struct Entry
        {
            SubscriptionID                   id;
            std::shared_ptr<IHandlerBase>    handler;
        };

        mutable std::mutex m_mutex;
        std::unordered_map<std::type_index, std::vector<Entry>> m_handlers;
        std::atomic<SubscriptionID> m_nextId { 0 };
    };
}
