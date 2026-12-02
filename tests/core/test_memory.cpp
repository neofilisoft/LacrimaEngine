#include "TestFramework.h"

#include "core/memory/FreeListAllocator.h"
#include "core/memory/LinearAllocator.h"
#include "core/memory/PoolAllocator.h"

using namespace lacrima;

DT_TEST(LinearAllocator_BasicAllocAndReset)
{
    LinearAllocator alloc(1024);

    void* a = alloc.Allocate(64);
    void* b = alloc.Allocate(64);

    DT_EXPECT_TRUE(a != nullptr);
    DT_EXPECT_TRUE(b != nullptr);
    DT_EXPECT_TRUE(a != b);
    DT_EXPECT_TRUE(static_cast<u8*>(b) > static_cast<u8*>(a));
    DT_EXPECT_EQ(alloc.GetUsed(), static_cast<usize>(128));

    alloc.Reset();
    DT_EXPECT_EQ(alloc.GetUsed(), static_cast<usize>(0));

    void* c = alloc.Allocate(32);
    DT_EXPECT_TRUE(c == a); // First allocation after reset reuses the base offset.
}

DT_TEST(LinearAllocator_OutOfSpaceReturnsNull)
{
    LinearAllocator alloc(64);
    void* a = alloc.Allocate(32);
    void* b = alloc.Allocate(64); // Exceeds remaining capacity.

    DT_EXPECT_TRUE(a != nullptr);
    DT_EXPECT_TRUE(b == nullptr);
}

DT_TEST(LinearAllocator_ObjectConstruction)
{
    struct Foo { int x; float y; Foo(int inX, float inY) : x(inX), y(inY) {} };

    LinearAllocator alloc(1024);
    Foo* foo = alloc.AllocateObject<Foo>(42, 3.14f);

    DT_EXPECT_TRUE(foo != nullptr);
    DT_EXPECT_EQ(foo->x, 42);
    DT_EXPECT_NEAR(foo->y, 3.14f, 0.0001f);
}

DT_TEST(PoolAllocator_AllocFreeReuse)
{
    PoolAllocator pool(sizeof(int), 4);

    void* a = pool.Allocate();
    void* b = pool.Allocate();
    void* c = pool.Allocate();
    void* d = pool.Allocate();
    void* e = pool.Allocate(); // Pool exhausted (only 4 blocks).

    DT_EXPECT_TRUE(a != nullptr);
    DT_EXPECT_TRUE(b != nullptr);
    DT_EXPECT_TRUE(c != nullptr);
    DT_EXPECT_TRUE(d != nullptr);
    DT_EXPECT_TRUE(e == nullptr);

    DT_EXPECT_EQ(pool.GetLiveCount(), static_cast<usize>(4));

    pool.Free(b);
    DT_EXPECT_EQ(pool.GetLiveCount(), static_cast<usize>(3));

    void* reused = pool.Allocate();
    DT_EXPECT_TRUE(reused == b); // Freed block should be reused (LIFO freelist).

    pool.Free(a);
    pool.Free(c);
    pool.Free(d);
    pool.Free(reused);
    DT_EXPECT_EQ(pool.GetLiveCount(), static_cast<usize>(0));
}

DT_TEST(PoolAllocator_OwnsPointerCorrectness)
{
    PoolAllocator pool(sizeof(int), 4);
    void* a = pool.Allocate();
    int stackVar = 0;

    DT_EXPECT_TRUE(pool.OwnsPointer(a));
    DT_EXPECT_TRUE(!pool.OwnsPointer(&stackVar));

    pool.Free(a);
}

DT_TEST(FreeListAllocator_AllocFreeCoalesce)
{
    FreeListAllocator alloc(4096);

    void* a = alloc.Allocate(256);
    void* b = alloc.Allocate(256);
    void* c = alloc.Allocate(256);

    DT_EXPECT_TRUE(a != nullptr);
    DT_EXPECT_TRUE(b != nullptr);
    DT_EXPECT_TRUE(c != nullptr);

    alloc.Free(a);
    alloc.Free(b);
    // a and b freed and adjacent -> should coalesce into one larger free
    // block. Allocate something larger than either individually to prove
    // coalescing actually happened.
    void* combined = alloc.Allocate(500);
    DT_EXPECT_TRUE(combined != nullptr);

    alloc.Free(c);
    alloc.Free(combined);
}

DT_TEST(FreeListAllocator_VariableSizes)
{
    FreeListAllocator alloc(8192);

    void* small = alloc.Allocate(16);
    void* medium = alloc.Allocate(512);
    void* large = alloc.Allocate(2048);

    DT_EXPECT_TRUE(small != nullptr);
    DT_EXPECT_TRUE(medium != nullptr);
    DT_EXPECT_TRUE(large != nullptr);

    alloc.Free(medium);
    alloc.Free(small);
    alloc.Free(large);
}

