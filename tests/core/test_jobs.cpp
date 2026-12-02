#include "TestFramework.h"

#include "core/jobs/Async.h"
#include "core/jobs/JobSystem.h"

#include <atomic>
#include <mutex>
#include <string>
#include <vector>

using namespace lacrima;

DT_TEST(JobSystem_SimpleGraphRunsAllNodes)
{
    lacrima::JobSystem::Get().Initialize(4);

    std::atomic<int> counter{ 0 };
    TaskGraph graph;

    for (int i = 0; i < 10; ++i)
    {
        graph.AddTask([&counter]() { counter.fetch_add(1, std::memory_order_relaxed); }, "IncrementTask");
    }
    graph.Finalize();

    lacrima::JobSystem::Get().RunGraph(graph);

    DT_EXPECT_EQ(counter.load(), 10);

    lacrima::JobSystem::Get().Shutdown();
}

DT_TEST(JobSystem_DependencyOrderingRespected)
{
    lacrima::JobSystem::Get().Initialize(4);

    std::mutex orderMutex;
    std::vector<int> order;

    TaskGraph graph;
    auto& taskA = graph.AddTask([&]() {
        std::lock_guard<std::mutex> lock(orderMutex);
        order.push_back(1);
    }, "A");

    auto& taskB = graph.AddTask([&]() {
        std::lock_guard<std::mutex> lock(orderMutex);
        order.push_back(2);
    }, "B");

    auto& taskC = graph.AddTask([&]() {
        std::lock_guard<std::mutex> lock(orderMutex);
        order.push_back(3);
    }, "C");

    taskB.After(taskA);
    taskC.After(taskB);
    graph.Finalize();

    lacrima::JobSystem::Get().RunGraph(graph);

    DT_EXPECT_EQ(order.size(), static_cast<usize>(3));
    if (order.size() == 3)
    {
        DT_EXPECT_EQ(order[0], 1);
        DT_EXPECT_EQ(order[1], 2);
        DT_EXPECT_EQ(order[2], 3);
    }

    lacrima::JobSystem::Get().Shutdown();
}

DT_TEST(JobSystem_IndependentBranchesBothRun)
{
    lacrima::JobSystem::Get().Initialize(4);

    std::atomic<bool> branchARan{ false };
    std::atomic<bool> branchBRan{ false };

    TaskGraph graph;
    graph.AddTask([&]() { branchARan.store(true); }, "BranchA");
    graph.AddTask([&]() { branchBRan.store(true); }, "BranchB");
    graph.Finalize();

    lacrima::JobSystem::Get().RunGraph(graph);

    DT_EXPECT_TRUE(branchARan.load());
    DT_EXPECT_TRUE(branchBRan.load());

    lacrima::JobSystem::Get().Shutdown();
}

DT_TEST(JobSystem_GraphReusableAcrossMultipleRuns)
{
    lacrima::JobSystem::Get().Initialize(4);

    std::atomic<int> counter{ 0 };
    TaskGraph graph;
    graph.AddTask([&counter]() { counter.fetch_add(1); }, "Task");
    graph.Finalize();

    lacrima::JobSystem::Get().RunGraph(graph);
    lacrima::JobSystem::Get().RunGraph(graph);
    lacrima::JobSystem::Get().RunGraph(graph);

    DT_EXPECT_EQ(counter.load(), 3);

    lacrima::JobSystem::Get().Shutdown();
}

DT_TEST(JobSystem_DiamondDependencyGraph)
{
    lacrima::JobSystem::Get().Initialize(4);

    std::mutex orderMutex;
    std::vector<std::string> order;

    TaskGraph graph;
    auto& a = graph.AddTask([&]() {
        std::lock_guard<std::mutex> lock(orderMutex);
        order.push_back("A");
    }, "A");
    auto& b = graph.AddTask([&]() {
        std::lock_guard<std::mutex> lock(orderMutex);
        order.push_back("B");
    }, "B");
    auto& c = graph.AddTask([&]() {
        std::lock_guard<std::mutex> lock(orderMutex);
        order.push_back("C");
    }, "C");
    auto& d = graph.AddTask([&]() {
        std::lock_guard<std::mutex> lock(orderMutex);
        order.push_back("D");
    }, "D");

    b.After(a);
    c.After(a);
    d.After(b);
    d.After(c);
    graph.Finalize();

    lacrima::JobSystem::Get().RunGraph(graph);

    DT_EXPECT_EQ(order.size(), static_cast<usize>(4));
    if (order.size() == 4)
    {
        DT_EXPECT_EQ(order[0], std::string("A"));
        DT_EXPECT_EQ(order[3], std::string("D"));
    }

    lacrima::JobSystem::Get().Shutdown();
}

DT_TEST(Async_FutureReturnsValue)
{
    lacrima::JobSystem::Get().Initialize(4);

    Future<int> future = Async([]() -> int {
        return 21 * 2;
    });

    const int result = future.Get();
    DT_EXPECT_EQ(result, 42);

    lacrima::JobSystem::Get().Shutdown();
}

DT_TEST(Async_VoidFutureCompletes)
{
    lacrima::JobSystem::Get().Initialize(4);

    std::atomic<bool> ran{ false };
    Future<void> future = Async([&]() { ran.store(true); });
    future.Wait();

    DT_EXPECT_TRUE(ran.load());

    lacrima::JobSystem::Get().Shutdown();
}


