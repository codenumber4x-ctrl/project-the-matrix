#pragma once

#include <nanobind/nanobind.h>
#include <nanobind/ndarray.h>

#include <chrono>
#include <functional>
#include <future>
#include <memory>
#include <vector>

#include "core/errors/outcome.hpp"
#include "engine/process/process.hpp"

/// What all files of this folder share. Arrays go out as numpy, problems become MatrixError.
namespace matrix::python {

[[noreturn]] inline void raise_error(const Problem& problem,
                                     const nanobind::object& mistakes = nanobind::tuple()) {
    const nanobind::object kind = nanobind::module_::import_("matrix.errors").attr("MatrixError");
    PyErr_SetObject(kind.ptr(), kind(problem.code, problem.text, problem.fix, mistakes).ptr());
    throw nanobind::python_error();
}

template <class T>
T value_or_raise(Outcome<T> outcome) {
    if (!outcome) raise_error(outcome.problem());
    return std::move(outcome.value());
}

/// Hands a list over to numpy, without copying.
template <class T>
nanobind::object given_away(std::vector<T> list) {
    auto kept = std::make_unique<std::vector<T>>(std::move(list));
    T* start = kept->data();
    const std::size_t count = kept->size();
    const nanobind::capsule owner(kept.release(), [](void* list_again) noexcept {
        const std::unique_ptr<std::vector<T>> ends_here(static_cast<std::vector<T>*>(list_again));
    });
    return nanobind::cast(nanobind::ndarray<nanobind::numpy, T, nanobind::ndim<1>>(start, {count}, owner));
}

template <std::size_t Width, class Row>
nanobind::object given_away_rows(const std::vector<Row>& rows) {
    std::vector<double> flat;
    flat.reserve(Width * rows.size());
    for (const auto& row : rows) flat.insert(flat.end(), row.begin(), row.end());
    return given_away(std::move(flat)).attr("reshape")(rows.size(), Width);
}

/// Runs work that may take long. Other Python threads go on. `meanwhile` is called again and again in the
/// thread of the caller. When it throws, as it does after Ctrl+C, `give_up` is called, the outside programs
/// are ended, and what it threw goes on once the work is over.
template <class Work>
auto wait_for(
    Work work, const std::function<void()>& meanwhile, const std::function<void()>& give_up = [] {}) {
    auto answer = std::async(std::launch::async, std::move(work));
    const auto is_ready = [&](std::chrono::milliseconds longest) {
        const nanobind::gil_scoped_release others_may_run;
        return answer.wait_for(longest) == std::future_status::ready;
    };
    try {
        while (!is_ready(std::chrono::milliseconds(100))) {
            if (PyErr_CheckSignals() != 0) throw nanobind::python_error();
            meanwhile();
        }
        meanwhile();
    } catch (...) {
        give_up();
        // Again and again, because the work may still be about to start a program.
        do {
            engine::end_programs();
        } while (!is_ready(std::chrono::milliseconds(100)));
        throw;
    }
    return answer.get();
}

template <class Work>
auto wait_for(Work work) {
    return wait_for(std::move(work), [] {});
}

}  // namespace matrix::python
