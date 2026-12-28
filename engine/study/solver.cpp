#include "engine/study/solver.hpp"

namespace matrix::engine {
namespace {

std::map<std::string, Solver>& solvers() {
    static std::map<std::string, Solver> all;
    return all;
}

}  // namespace

void add_solver(const std::string& name, const Solver& solver) { solvers()[name] = solver; }

const Solver* find_solver(const std::string& name) {
    const auto found = solvers().find(name);
    return found == solvers().end() ? nullptr : &found->second;
}

}  // namespace matrix::engine
