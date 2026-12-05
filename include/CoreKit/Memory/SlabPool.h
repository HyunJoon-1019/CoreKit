#pragma once
#include "../CoreKitTypes.h"
#include "MemoryPool.h"
#include <initializer_list>
#include <map>
#include <memory>
#include <cstddef>

namespace CoreKit
{
    /**
     * @brief 다중 크기-버킷(Slab) 메모리 풀.
     *
     * 네트워크 패킷처럼 크기가 다양한 버퍼를 효율적으로 재사용합니다.
     * Acquire(requestedSize) 호출 시 요청 크기 이상인 가장 작은 버킷에서
     * O(log N)으로 버퍼를 할당하며, 반납 시 shared_ptr 소멸자를 통해
     * 해당 버킷으로 자동 반환됩니다.
     *
     * 요청 크기가 등록된 최대 버킷보다 크면 일반 heap 할당합니다.
     *
     * ### 사용 예시
     * @code
     * SlabPool slab({ 128, 512, 4096, 65536 }, 64);
     *
     * auto buf = slab.Acquire(300);   // 512-byte 버킷에서 할당
     * buf->resize(300);
     * // buf가 scope를 벗어나면 512-byte 풀로 자동 반납
     * @endcode
     */
    class COREKIT_API SlabPool
    {
    public:
        using BufferPtr = std::shared_ptr<std::vector<uint8_t>>;

        /**
         * @param bucketSizes    버킷 크기 목록 (오름차순 정렬 권장).
         * @param bucketsPerSlab 버킷당 초기 할당 개수 (기본: 64).
         */
        SlabPool(std::initializer_list<size_t> bucketSizes,
                 size_t bucketsPerSlab = 64);
        /** @brief C-ABI 용 배열 생성자 */
        SlabPool(const size_t* bucketSizes, size_t count,
                 size_t bucketsPerSlab = 64);
        ~SlabPool();

        SlabPool(const SlabPool&)            = delete;
        SlabPool& operator=(const SlabPool&) = delete;
        SlabPool(SlabPool&&)                 = delete;
        SlabPool& operator=(SlabPool&&)      = delete;

        /**
         * @brief 요청 크기에 맞는 최소 버킷에서 버퍼를 할당합니다.
         * @param requestedSize 필요한 바이트 수.
         * @return shared_ptr<vector<uint8_t>>. 소멸 시 풀로 자동 반납.
         *         largest bucket < requestedSize 이면 일반 heap 할당.
         */
        BufferPtr Acquire(size_t requestedSize);

        // ── 조회 ─────────────────────────────────────────────────────
        size_t GetBucketCount()                    const;
        size_t GetAvailableCount(size_t bucketSize) const;
        size_t GetTotalCapacity (size_t bucketSize) const;

    private:
        // key = 버킷 크기, value = MemoryPool
        std::map<size_t, std::unique_ptr<MemoryPool>> m_pools;
    };
}
