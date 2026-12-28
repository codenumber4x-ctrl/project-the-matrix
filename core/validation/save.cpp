#include "core/validation/save.hpp"

#include <algorithm>

namespace matrix::validation {

std::vector<double> Save::times(double step_s, double end_s) const {
    std::vector<double> times;
    // Counted, and not added up, so that no rounding piles up.
    const auto add_multiples = [&](double length_s) {
        for (int i = 1; length_s > 0.0 && i * length_s < end_s; ++i) times.push_back(i * length_s);
    };
    add_multiples(every_steps * step_s);
    add_multiples(every_s);
    times.insert(times.end(), at_s.begin(), at_s.end());
    std::ranges::sort(times);
    const double same = 1e-9 * end_s;
    std::vector<double> kept;
    for (const double time : times) {
        if (time > same && time < end_s - same && (kept.empty() || time > kept.back() + same)) {
            kept.push_back(time);
        }
    }
    kept.push_back(end_s);
    return kept;
}

}  // namespace matrix::validation
