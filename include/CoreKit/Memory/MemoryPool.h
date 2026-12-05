#pragma once
#include "../CoreKitTypes.h"
#include <vector>
#include <memory>
#include <functional>

namespace CoreKit
{
    /**
     * @brief 스레드 안전(Thread-Safe)한 제로-카피(Zero-Copy) 버퍼 풀 시스템.
     * 네트워크 통신 등 잦은 메모리 생성/삭제로 인한 오버헤드와 단편화를 완벽하게 막아줍니다.
     */
    class COREKIT_API MemoryPool
    {
    public:
        using BufferPtr = std::shared_ptr<std::vector<uint8_t>>;

        MemoryPool(size_t bufferSize, size_t initialCapacity);
        ~MemoryPool();

        /**
         * @brief 풀에서 버퍼를 하나 꺼내옵니다. 사용이 끝나면 shared_ptr의 특성에 의해 풀로 자동 반납됩니다.
         * 풀이 고갈된 경우 온디맨드로 버퍼를 확장하며, 이때 SetOnExpand 콜백이 호출됩니다.
         */
        BufferPtr Acquire();

        size_t GetAvailableCount() const;
        size_t GetTotalCapacity() const;

        /**
         * @brief 풀이 고갈되어 온디맨드 확장이 발생할 때 호출되는 콜백을 등록합니다.
         * @param callback 인자로 확장 후 총 용량(totalCapacity)을 받습니다.
         */
        void SetOnExpand(std::function<void(size_t totalCapacity)> callback);

        /// 누적 온디맨드 확장 횟수를 반환합니다.
        size_t GetExpandCount() const;

        /**
         * @brief 풀을 목표 용량으로 수충(Trim)합니다. (L4)
         * 버스트 이후 유휴 중인 비우를 해제하여 RSS 증가를 억제합니다.
         * @param targetCapacity 목표 총 용량. 현재 풀에 대기 중인 버퍼 수보다 크면 사용 가능한 한도 내에서 뺄님.
         * @return 실제로 해제된 버퍼 수
         */
        size_t Trim(size_t targetCapacity);

    private:
        struct Impl;
        std::shared_ptr<Impl> m_impl;
    };
}
