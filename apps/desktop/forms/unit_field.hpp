#pragma once

#include <QLineEdit>
#include <optional>
#include <string>

#include "core/units/quantity.hpp"

namespace matrix::desktop {

/// The dimension with this name, or nothing when it is not one.
std::optional<units::Dimension> dimension_named(const std::string& name);

/// A value with its unit, such as "2 mm". A mistake shows at once, while the user types.
class UnitField : public QLineEdit {
    Q_OBJECT
  public:
    UnitField(units::Dimension dimension, bool may_be_empty, QWidget* parent = nullptr);

    /// Empty when the value can be used.
    [[nodiscard]] QString mistake() const;

  signals:
    void checked(const QString& mistake);

  private:
    units::Dimension dimension_;
    bool may_be_empty_;
};

}  // namespace matrix::desktop
