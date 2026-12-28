#pragma once

#include <QFormLayout>
#include <QLabel>
#include <QWidget>
#include <functional>
#include <vector>

#include "apps/desktop/session.hpp"

namespace matrix::desktop {

/// One field for each input of a command, so that a new command gets its form without new window code.
class Form : public QWidget {
    Q_OBJECT
  public:
    /// `chosen` are the selected items. They fill the fields that ask for items.
    Form(const CommandInfo& info, const Session& session, const QStringList& chosen, const Json& preset,
         QWidget* parent = nullptr);

    /// The filled inputs. Fields left empty are left out, so that the command's own standard counts.
    [[nodiscard]] Json values() const;
    /// The first mistake, or empty. It also moves the cursor there.
    QString check();
    /// Fills the item fields from the selection again.
    void take_selection(const QStringList& chosen);
    [[nodiscard]] bool asks_for_items() const;

  private:
    struct Field {
        InputInfo info;
        QWidget* widget = nullptr;
        QLabel* note = nullptr;
        std::function<Json()> read;
        std::function<void(const Json&)> write;
        std::function<QString()> mistake;
    };

    void add(const InputInfo& input);
    void make_text(Field& field);
    void make_number(Field& field);
    void make_flag(Field& field);
    void make_choice(Field& field);
    void make_item(Field& field);
    void make_items(Field& field);
    void make_path(Field& field);
    void make_table(Field& field);
    void make_quantity(Field& field);

    const Session& session_;
    std::string command_;
    QFormLayout* rows_;
    std::vector<Field> fields_;
};

/// The kind of item that an input is about, from its name: part, mesh, material, study, run. Empty: any.
std::string kind_wanted(const InputInfo& input);

}  // namespace matrix::desktop
