#pragma once

#include <string>
#include <vector>

namespace matrix {

/// The known word that looks most like this one, or empty if none is near.
std::string closest(const std::string& word, const std::vector<std::string>& known);

/// For the end of a message: ". Did you mean \"lift\"?", or nothing.
std::string did_you_mean(const std::string& word, const std::vector<std::string>& known);

}  // namespace matrix
