#pragma once

#include <QColor>
#include <QIcon>
#include <QString>
#include <string>

namespace matrix::desktop {

/// How a state looks. Each has its own shape and word, not only its own colour.
struct StateLook {
    QString word;
    QColor colour;
};

/// ok, warning, missing, out_of_date, running, or failed. Anything else counts as ok.
StateLook look_of(const std::string& state);
QIcon state_icon(const std::string& state);

/// A round patch in the colour of a part.
QIcon colour_icon(const QColor& colour);

}  // namespace matrix::desktop
