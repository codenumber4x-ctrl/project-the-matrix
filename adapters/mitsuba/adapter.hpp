#pragma once

#include <memory>

#include "adapters/contract/adapter.hpp"
#include "adapters/contract/renderer.hpp"

/// Mitsuba 3, unchanged, in a Python of its own. render.py runs there and does one order at a time.
namespace matrix::mitsuba {

/// Everything it can do, as a tool: its list of parts, and its functions on files.
std::shared_ptr<const adapters::Adapter> make_adapter();
/// The same tool in the job of a renderer.
std::shared_ptr<const adapters::Renderer> make_renderer();

/// The scene of one picture in Mitsuba's words, as its load_dict wants it.
Json convert_scene(const adapters::RenderOrder& order, const adapters::RenderMoment& moment);

/// Settings under `own` that Mitsuba does not have, by its own list.
std::vector<Problem> check_own(const pictures::Setup& setup, const std::vector<pictures::Look>& looks);

/// Runs render.py on one order, and gives its answer.
Outcome<Json> run_order(const Json& order, Progress& progress);

}  // namespace matrix::mitsuba
