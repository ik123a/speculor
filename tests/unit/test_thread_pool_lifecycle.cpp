#include "speculor/concurrency/thread_pool.hpp"

#include <chrono>
#include <cstdlib>
#include <stdexcept>

int main() {
    using namespace std::chrono_literals;
    try {
        speculor::ThreadPool zero(0);
        return 1;
    } catch (const std::invalid_argument&) {
        // A pool with no workers cannot deliver a result.
    }

    speculor::ThreadPool pool(1);
    auto pending = pool.enqueue([] { return 42; });
    pool.stop();
    if (pending.wait_for(1s) != std::future_status::ready || pending.get() != 42) {
        return 2;
    }
    try {
        pool.enqueue([] { return 43; });
        return 3;
    } catch (const std::runtime_error&) {
        return 0;
    }
}
