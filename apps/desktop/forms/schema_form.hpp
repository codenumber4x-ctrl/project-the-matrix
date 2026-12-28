#pragma once

#include <QWidget>
#include <QVBoxLayout>
#include <functional>

#include "core/validation/schema.hpp"

namespace matrix::desktop {

/// Every field that a kind of settings file can have, also those that are not in the file yet. The window
/// makes it from the same list as the checks, so a new field has a form at once.
class SchemaForm : public QWidget {
    Q_OBJECT
  public:
    /// `change` gets the way to a value, such as lights[1].strength, and its new text. Null removes it.
    using Change = std::function<void(const std::string& path, const Json& value)>;
    SchemaForm(const validation::Field& about, const Json& values, bool all, Change change,
               QWidget* parent = nullptr);

  private:
    void add_fields(const validation::Field& about, const Json& values, const std::string& path);
    void add_list(const validation::Field& field, const Json& entries, const std::string& path);
    void add_field(const validation::Field& field, const Json& value, const std::string& path);
    void add_heading(const std::string& name, const std::string& help);
    void change_later(const std::string& path, const Json& value);

    bool all_;
    Change change_;
    QVBoxLayout* rows_;
};

}  // namespace matrix::desktop
