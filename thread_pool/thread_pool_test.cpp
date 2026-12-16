#include <chrono>
#include <cstdlib>
#include <future>
#include <iostream>
#include <stdexcept>
#include <vector>

#include "thread_pool.cpp"

namespace {

int failures = 0;

void expect(bool condition, const char* description) {
    if (condition) {
        std::cout << "[PASS] " << description << std::endl;
    } else {
        std::cerr << "[FAIL] " << description << '\n';
        ++failures;
    }
}

void test_rejects_zero_workers() {
    bool rejected = false;
    try {
        ThreadPool pool(0);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }

    expect(rejected, "constructing with zero workers throws");
}

void test_runs_tasks_in_submission_order() {
    std::vector<int> executed;
    const std::vector<int> expected{0, 1, 2, 3, 4, 5, 6, 7};
    ThreadPool pool(1);

    for (int task : expected) {
        pool.submit([&executed, task] { executed.push_back(task); });
    }

    pool.shutdown();
    expect(executed == expected, "shutdown drains tasks in submission order with one worker");
}

void test_runs_tasks_concurrently() {
    std::promise<void> first_started;
    std::promise<void> second_started;
    auto first_start = first_started.get_future();
    auto second_start = second_started.get_future();
    ThreadPool pool(2);

    std::promise<void> release;
    const auto release_signal = release.get_future().share();

    pool.submit([&first_started, release_signal] {
        first_started.set_value();
        release_signal.wait();
    });
    pool.submit([&second_started, release_signal] {
        second_started.set_value();
        release_signal.wait();
    });

    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    const bool both_started = first_start.wait_until(deadline) == std::future_status::ready &&
                              second_start.wait_until(deadline) == std::future_status::ready;

    release.set_value();
    expect(both_started, "both tasks start before either can finish");
    pool.shutdown();
}

void test_continues_after_task_throws() {
    bool ran = false;
    ThreadPool pool(1);

    pool.submit([] { throw std::runtime_error("task failed"); });
    pool.submit([&ran] { ran = true; });

    pool.shutdown();
    expect(ran, "the worker continues after a task throws");
}

void test_shuts_down_when_idle() {
    ThreadPool pool(2);

    pool.shutdown();
    pool.shutdown();

    bool rejected = false;
    try {
        pool.submit([] {});
    } catch (const std::runtime_error&) {
        rejected = true;
    }

    expect(rejected, "repeated shutdown on an idle pool returns and later submissions throw");
}

void test_drains_tasks_on_destruction() {
    constexpr int task_count = 8;
    int completed = 0;

    {
        ThreadPool pool(1);
        for (int task = 0; task < task_count; ++task) {
            pool.submit([&completed] { ++completed; });
        }
    }

    expect(completed == task_count, "destruction waits for all submitted tasks");
}

}  // namespace

int main() {
    test_rejects_zero_workers();
    test_runs_tasks_in_submission_order();
    test_runs_tasks_concurrently();
    test_continues_after_task_throws();
    test_shuts_down_when_idle();
    test_drains_tasks_on_destruction();

    if (failures != 0) {
        std::cerr << failures << " test(s) failed\n";
        return EXIT_FAILURE;
    }

    std::cout << "All thread pool tests passed.\n";
    return EXIT_SUCCESS;
}
