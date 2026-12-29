/**
 * @file test_queue.cpp
 * @brief The queue between threads: order, limit, waiting, closing.
 */

#include "check.hpp"
#include "tests.hpp"

#include "../Threads/ThreadSafeQueue.h"

#include <chrono>
#include <deque>
#include <future>
#include <memory>
#include <stdexcept>
#include <thread>
#include <utility>
#include <vector>

namespace {

    using namespace std::chrono_literals;

    /** @brief Long enough for any computer; reached only if a test fails. */
    constexpr auto patience = 10s;

    /** @brief Is the thread still waiting? Gives it time to finish by mistake. */
    template <typename T>
    bool is_waiting(const std::future<T>& result)
    {
        return result.wait_for(50ms) == std::future_status::timeout;
    }

    void values_leave_in_order()
    {
        ThreadSafeQueue<int> queue;
        CHECK(!queue.tryPop());

        CHECK(queue.push(1));
        CHECK(queue.push(2));
        CHECK(queue.push(3));
        CHECK(queue.tryPop() == 1);
        CHECK(queue.waitPop() == 2);
        CHECK(queue.getSize() == 1);
        CHECK(queue.waitPopFor(1ms) == 3);
        CHECK(queue.getSize() == 0);
        CHECK(!queue.tryPop());
    }

    void values_are_moved_not_copied()
    {
        ThreadSafeQueue<std::unique_ptr<int>> queue;   // cannot be copied at all
        queue.push(std::make_unique<int>(7));

        const auto value = queue.tryPop();
        CHECK(value && **value == 7);
    }

    void full_queue_forgets_the_oldest()
    {
        ThreadSafeQueue<int> queue(3);
        for (int i = 1; i <= 5; ++i)
            CHECK(queue.push(i));

        auto batch = queue.takeAll();
        CHECK((batch.values == std::deque<int>{ 3, 4, 5 }));
        CHECK(batch.lostCount == 2);

        queue.push(6);
        batch = queue.takeAll();
        CHECK((batch.values == std::deque<int>{ 6 }));
        CHECK(batch.lostCount == 0);          // counted from the last takeAll()
        CHECK(!queue.tryPop());
    }

    void important_values_are_not_forgotten()
    {
        ThreadSafeQueue<int> queue(3, [](int value) { return value < 100; });
        for (int value : { 100, 1, 2, 101, 3, 4 })
            queue.push(value);

        auto batch = queue.takeAll();
        CHECK((batch.values == std::deque<int>{ 100, 101, 4 }));   // the order is kept
        CHECK(batch.lostCount == 3);

        // if all are important, the limit gives way
        for (int value : { 100, 101, 102, 103 })
            queue.push(value);
        batch = queue.takeAll();
        CHECK(batch.values.size() == 4);
        CHECK(batch.lostCount == 0);
    }

    void queue_without_room_is_refused()
    {
        bool refused = false;
        try { ThreadSafeQueue<int> queue(0); }
        catch (const std::invalid_argument&) { refused = true; }
        CHECK(refused);
    }

    void waiting_ends_when_a_value_comes()
    {
        ThreadSafeQueue<int> queue;
        auto result = std::async(std::launch::async, [&] { return queue.waitPop(); });
        CHECK(is_waiting(result));

        queue.push(42);
        CHECK(result.get() == 42);

        // a long wait is cut short too: this is how a command ends a delay
        auto delay = std::async(std::launch::async, [&] { return queue.waitPopFor(patience); });
        CHECK(is_waiting(delay));

        const auto start = std::chrono::steady_clock::now();
        queue.push(43);
        CHECK(delay.get() == 43);
        CHECK(std::chrono::steady_clock::now() - start < patience / 2);
    }

    void waiting_ends_when_the_time_is_over()
    {
        ThreadSafeQueue<int> queue;
        const auto start = std::chrono::steady_clock::now();
        CHECK(!queue.waitPopFor(30ms));
        CHECK(std::chrono::steady_clock::now() - start >= 30ms);
        CHECK(!queue.isClosed());
    }

    void closing_wakes_everyone()
    {
        ThreadSafeQueue<int> queue;
        auto first = std::async(std::launch::async, [&] { return queue.waitPop(); });
        auto second = std::async(std::launch::async, [&] { return queue.waitPopFor(patience); });
        CHECK(is_waiting(first));
        CHECK(is_waiting(second));

        const auto start = std::chrono::steady_clock::now();
        queue.close();
        CHECK(!first.get());
        CHECK(!second.get());
        CHECK(std::chrono::steady_clock::now() - start < patience / 2);
    }

    void closed_queue_gives_what_it_has()
    {
        ThreadSafeQueue<int> queue;
        queue.push(1);
        queue.close();

        CHECK(queue.isClosed());
        CHECK(!queue.push(2));
        CHECK(queue.waitPop() == 1);
        CHECK(!queue.waitPop());         // does not hang
    }

    /** @brief Three threads add, two take: nothing is lost, doubled or out of order. */
    void many_threads_at_once()
    {
        constexpr int producers = 3;
        constexpr int consumers = 2;
        constexpr int count = 20000;

        using Value = std::pair<int, int>;   // who added it, and its number
        ThreadSafeQueue<Value> queue;

        std::vector<std::vector<Value>> taken(consumers);   // each thread has its own
        std::vector<std::thread> takers;
        for (auto& mine : taken)
            takers.emplace_back([&queue, &mine] { while (auto value = queue.waitPop()) mine.push_back(*value); });

        std::vector<std::thread> adders;
        for (int who = 0; who < producers; ++who)
            adders.emplace_back([&queue, who] { for (int i = 0; i < count; ++i) queue.push({ who, i }); });

        for (auto& thread : adders)
            thread.join();
        queue.close();
        for (auto& thread : takers)
            thread.join();

        std::vector<std::vector<int>> seen(producers, std::vector<int>(count, 0));
        bool in_order = true;
        for (const auto& mine : taken)
        {
            std::vector<int> last(producers, -1);
            for (const auto& [who, number] : mine)
            {
                in_order = in_order && number > last[who];
                last[who] = number;
                ++seen[who][number];
            }
        }
        CHECK(in_order);

        bool each_once = true;
        for (const auto& numbers : seen)
            for (int times : numbers)
                each_once = each_once && times == 1;
        CHECK(each_once);
    }

} // namespace

void test_queue()
{
    values_leave_in_order();
    values_are_moved_not_copied();
    full_queue_forgets_the_oldest();
    important_values_are_not_forgotten();
    queue_without_room_is_refused();
    waiting_ends_when_a_value_comes();
    waiting_ends_when_the_time_is_over();
    closing_wakes_everyone();
    closed_queue_gives_what_it_has();
    many_threads_at_once();
}
