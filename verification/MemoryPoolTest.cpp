#include <gtest/gtest.h>
#include "CoreKit/Memory/MemoryPool.h"
#include <vector>

using namespace CoreKit;

class MemoryPoolTest : public ::testing::Test {
protected:
    void SetUp() override {}
    void TearDown() override {}
};

TEST_F(MemoryPoolTest, BasicAcquireAndAutomaticRelease) {
    // 1024 bytes per buffer, initial capacity of 2
    MemoryPool pool(1024, 2);

    EXPECT_EQ(pool.GetTotalCapacity(), 2);
    EXPECT_EQ(pool.GetAvailableCount(), 2);

    {
        auto ptr1 = pool.Acquire();
        EXPECT_NE(ptr1, nullptr);
        EXPECT_EQ(ptr1->capacity(), 1024);
        EXPECT_EQ(pool.GetAvailableCount(), 1);

        auto ptr2 = pool.Acquire();
        EXPECT_NE(ptr2, nullptr);
        EXPECT_EQ(pool.GetAvailableCount(), 0);

        // Modify buffer data
        (*ptr1)[0] = 42;
    } 

    // Both ptr1 and ptr2 go out of scope here. The custom deleter of the shared_ptr
    // should automatically return them to the available pool.
    EXPECT_EQ(pool.GetAvailableCount(), 2);
}

TEST_F(MemoryPoolTest, ExhaustionAndExpansion) {
    // Capacity 2
    MemoryPool pool(128, 2);
    EXPECT_EQ(pool.GetTotalCapacity(), 2);

    std::vector<MemoryPool::BufferPtr> ptrs;
    
    // Acquire 2 
    for (int i = 0; i < 2; ++i) {
        auto p = pool.Acquire();
        EXPECT_NE(p, nullptr);
        ptrs.push_back(p);
    }
    
    EXPECT_EQ(pool.GetAvailableCount(), 0);
    EXPECT_EQ(pool.GetTotalCapacity(), 2);

    // Expand by acquiring a 3rd one when exhausted
    auto extra = pool.Acquire();
    EXPECT_NE(extra, nullptr);
    EXPECT_EQ(pool.GetTotalCapacity(), 3); // Total capacity increased!
    EXPECT_EQ(pool.GetAvailableCount(), 0);
    ptrs.push_back(extra);

    // Release all
    ptrs.clear();
    extra.reset();

    // The capacity should remain 3, and all 3 should be available
    EXPECT_EQ(pool.GetAvailableCount(), 3);
    EXPECT_EQ(pool.GetTotalCapacity(), 3);
}
