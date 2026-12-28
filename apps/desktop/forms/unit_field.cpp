#include "apps/desktop/forms/unit_field.hpp"

#include <QStyle>
#include <map>

#include "apps/desktop/text.hpp"

namespace matrix::desktop {

std::optional<units::Dimension> dimension_named(const std::string& name) {
    static const std::map<std::string, units::Dimension> known = {
        {"length", units::kLength},   {"mass", units::kMass},         {"time", units::kTime},
        {"force", units::kForce},     {"pressure", units::kPressure}, {"temperature", units::kTemperature},
        {"density", units::kDensity},
    };
    const auto found = known.find(name);
    return found == known.end() ? std::nullopt : std::optional(found->second);
}

UnitField::UnitField(units::Dimension dimension, bool may_be_empty, QWidget* parent)
    : QLineEdit(parent), dimension_(dimension), may_be_empty_(may_be_empty) {
    connect(this, &QLineEdit::textChanged, this, [this] {
        const QString found = mistake();
        setProperty("wrong", !found.isEmpty() && !text().isEmpty());
        style()->unpolish(this);
        style()->polish(this);
        emit checked(text().isEmpty() ? QString() : found);
    });
}

QString UnitField::mistake() const {
    if (text().trimmed().isEmpty()) return may_be_empty_ ? QString() : tr("Give a value with its unit");
    const auto read = units::parse_quantity(text().trimmed().toStdString(), dimension_);
    return read ? QString() : qs(read.problem().text) + ". " + qs(read.problem().fix);
}

}  // namespace matrix::desktop
