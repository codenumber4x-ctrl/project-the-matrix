#include "apps/desktop/panels/python_watch.hpp"

#include <vtkPython.h>

#include <chrono>
#include <utility>

namespace matrix::desktop {

PythonWatch::PythonWatch(std::function<void()> turn)
    : turn_(std::move(turn)), clock_([this] { ask_for_turns(); }) {}

PythonWatch::~PythonWatch() {
    {
        const std::lock_guard lock(guard_);
        ended_ = true;
    }
    changed_.notify_all();
    clock_.join();
    if (!asked_ || Py_IsInitialized() == 0) return;
    // Python may still hold the last question, which must not come after this is gone.
    busy_ = false;
    const auto python = PyGILState_Ensure();
    Py_MakePendingCalls();
    PyGILState_Release(python);
}

void PythonWatch::set_busy(bool busy) {
    {
        const std::lock_guard lock(guard_);
        busy_ = busy;
        stop_ = false;
    }
    changed_.notify_all();
}

void PythonWatch::ask_for_turns() {
    std::unique_lock lock(guard_);
    while (!ended_) {
        changed_.wait(lock, [this] { return ended_ || busy_; });
        changed_.wait_for(lock, std::chrono::milliseconds(50), [this] { return ended_; });
        if (ended_ || !busy_ || asked_.exchange(true)) continue;
        if (Py_AddPendingCall(&give_turn, this) != 0) asked_ = false;
    }
}

int PythonWatch::give_turn(void* watch) {
    auto& self = *static_cast<PythonWatch*>(watch);
    if (self.busy_ && !self.stop_) {
        Py_BEGIN_ALLOW_THREADS;
        self.turn_();
        Py_END_ALLOW_THREADS;
    }
    self.asked_ = false;
    if (!self.stop_.exchange(false)) return 0;
    PyErr_SetNone(PyExc_KeyboardInterrupt);
    return -1;
}

}  // namespace matrix::desktop
