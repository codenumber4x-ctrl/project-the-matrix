#include "engine/process/end_signal.hpp"

#include <fcntl.h>
#include <signal.h>
#include <unistd.h>

#include <array>
#include <atomic>
#include <cerrno>

namespace matrix::engine {
namespace {

std::atomic<int> way_in{-1};
static_assert(std::atomic<int>::is_always_lock_free);  // else a signal could not use it

void on_signal(int) {
    const int before = errno;
    ask_to_end();
    errno = before;
}

}  // namespace

void ask_to_end() {
    [[maybe_unused]] const auto written = ::write(way_in, "x", 1);  // a full pipe can be read too
}

int catch_end_signals() {
    std::array<int, 2> ends{-1, -1};
    if (::pipe2(ends.data(), O_CLOEXEC | O_NONBLOCK) != 0) return -1;
    way_in = ends[1];
    struct sigaction action{};
    action.sa_handler = on_signal;
    action.sa_flags = SA_RESTART;
    for (const int number : {SIGTERM, SIGINT}) ::sigaction(number, &action, nullptr);
    return ends[0];
}

}  // namespace matrix::engine
