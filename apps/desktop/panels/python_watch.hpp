#pragma once

#include <atomic>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <thread>

namespace matrix::desktop {

/// Python works on the thread of the window. This gives the window its turn many times a second while a
/// script runs, and can end the script as Ctrl+C would.
class PythonWatch {
  public:
    /// `turn` is called between two steps of the script.
    explicit PythonWatch(std::function<void()> turn);
    ~PythonWatch();
    PythonWatch(const PythonWatch&) = delete;
    PythonWatch& operator=(const PythonWatch&) = delete;

    void set_busy(bool busy);
    /// Raises KeyboardInterrupt in the script that runs now.
    void stop_script() { stop_ = busy_.load(); }

  private:
    static int give_turn(void* watch);
    void ask_for_turns();

    std::function<void()> turn_;
    std::atomic<bool> busy_{false}, stop_{false}, asked_{false};
    std::mutex guard_;
    std::condition_variable changed_;
    bool ended_ = false;
    std::thread clock_;
};

}  // namespace matrix::desktop
