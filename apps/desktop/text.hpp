#pragma once

#include <QString>
#include <filesystem>
#include <string>

namespace matrix::desktop {

inline QString qs(const std::string& text) { return QString::fromStdString(text); }
inline QString qs(const std::filesystem::path& path) { return QString::fromStdString(path.string()); }

/// "out_of_date" becomes "Out of date".
inline QString plain(const std::string& word) {
    QString text = qs(word).replace('_', ' ').replace('-', ' ');
    if (!text.isEmpty()) text[0] = text[0].toUpper();
    return text;
}

}  // namespace matrix::desktop
