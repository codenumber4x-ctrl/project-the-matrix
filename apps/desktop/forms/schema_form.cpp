#include "apps/desktop/forms/schema_form.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTimer>
#include <algorithm>

#include "apps/desktop/layout.hpp"
#include "apps/desktop/text.hpp"
#include "core/files/yaml.hpp"

namespace matrix::desktop {
namespace {

using validation::Field;

QString shown(const Json& value) {
    if (value.is_null()) return {};
    if (value.is_string()) return qs(value.get<std::string>());
    if (!value.is_array()) return qs(value.is_structured() ? yaml::write_short(value) : value.dump());
    QStringList parts;
    for (const auto& one : value) parts << shown(one);
    return parts.join(", ");
}

/// A field with several values takes them with commas between, and a table as YAML on one line.
Outcome<Json> typed(const Field& field, const QString& text) {
    if (field.kind == "table") return yaml::read(text.toStdString(), field.name);
    if (field.count == 1)
        return field.kind == "text" ? Json(text.toStdString()) : yaml::meaning_of(text.toStdString());
    Json list = Json::array();
    for (const auto& one : text.split(',')) list.push_back(yaml::meaning_of(one.trimmed().toStdString()));
    return list;
}

/// Whether the field belongs to this block, as the rules of the schema say.
bool belongs(const Field& field, const Json& values, const Field& about) {
    if (field.when.field.empty()) return true;
    std::string chosen;
    for (const auto& other : about.fields) {
        if (other.name == field.when.field) chosen = other.standard;
    }
    if (values.contains(field.when.field)) chosen = shown(values[field.when.field]).toStdString();
    return std::ranges::find(field.when.values, chosen) != field.when.values.end();
}

/// A new entry of a list that is whole at once.
Json first_entry(const Field& list) {
    Json entry = Json::object();
    for (const auto& field : list.fields) {
        if (!field.required || !field.when.field.empty()) continue;
        const Json one = !field.choices.empty()   ? Json(field.choices.front())
                         : field.kind == "text"   ? Json("name")
                         : field.kind == "number" ? Json(0)
                         : field.kind == "time"   ? Json("0 s")
                                                  : Json("0 m");
        entry[field.name] = field.count > 1 ? Json(std::vector<Json>(field.count, one)) : one;
    }
    return entry;
}

}  // namespace

SchemaForm::SchemaForm(const Field& about, const Json& values, bool all, Change change, QWidget* parent)
    : QWidget(parent), all_(all), change_(std::move(change)), rows_(new QVBoxLayout(this)) {
    rows_->setContentsMargins(0, 0, 0, 0);
    rows_->setSpacing(scaled(8));
    add_fields(about, values, "");
}

/// The answer rebuilds this form, so it runs after the field is done.
void SchemaForm::change_later(const std::string& path, const Json& value) {
    QTimer::singleShot(0, this, [this, path, value] { change_(path, value); });
}

void SchemaForm::add_heading(const std::string& name, const std::string& help) {
    auto* text = new QLabel(plain(name));
    text->setProperty("role", "group");
    text->setToolTip(qs(help));
    rows_->addWidget(text);
}

void SchemaForm::add_fields(const Field& about, const Json& values, const std::string& path) {
    for (const auto& field : about.fields) {
        if (field.name == "format" || (path.empty() && field.name == "name")) continue;
        if (!belongs(field, values, about)) continue;
        const bool there = values.contains(field.name);
        if (!there && !all_ && !field.required) continue;
        const Json value = there ? values[field.name] : Json();
        const auto place = path.empty() ? field.name : path + "." + field.name;
        if (field.kind == "block") {
            add_heading(field.name, field.help);
            add_fields(field, value.is_object() ? value : Json::object(), place);
        } else if (field.kind == "list") {
            add_list(field, value, place);
        } else {
            add_field(field, value, place);
        }
    }
}

void SchemaForm::add_list(const Field& field, const Json& entries, const std::string& path) {
    const std::size_t count = entries.is_array() ? entries.size() : 0;
    for (std::size_t i = 0; i < count; ++i) {
        const auto place = std::format("{}[{}]", path, i);
        add_heading(std::format("{} {}", field.name, i + 1), field.help);
        add_fields(field, entries[i], place);
        auto* remove = new QPushButton(tr("Remove"));
        remove->setObjectName(qs(place + ".remove"));
        connect(remove, &QPushButton::clicked, this, [this, place] { change_later(place, nullptr); });
        rows_->addWidget(remove, 0, Qt::AlignLeft);
    }
    auto* add = new QPushButton(tr("Add to %1").arg(plain(field.name).toLower()));
    add->setObjectName(qs(path + ".add"));
    add->setToolTip(qs(field.help));
    connect(add, &QPushButton::clicked, this, [this, path, count, entry = first_entry(field)] {
        change_later(count == 0 ? path : std::format("{}[{}]", path, count),
                     count == 0 ? Json::array({entry}) : entry);
    });
    rows_->addWidget(add, 0, Qt::AlignLeft);
}

void SchemaForm::add_field(const Field& field, const Json& value, const std::string& path) {
    QWidget* widget = nullptr;
    if (!field.choices.empty()) {
        auto* box = new QComboBox;
        for (const auto& choice : field.choices) box->addItem(qs(choice));
        box->setCurrentText(value.is_null() ? qs(field.standard) : shown(value));
        connect(box, &QComboBox::textActivated, this,
                [this, path](const QString& text) { change_later(path, text.toStdString()); });
        widget = box;
    } else if (field.kind == "flag") {
        auto* box = new QCheckBox;
        box->setChecked(value.is_boolean() ? value.get<bool>() : field.standard == "true");
        connect(box, &QCheckBox::clicked, this, [this, path](bool on) { change_later(path, on); });
        widget = box;
    } else {
        auto* line = new QLineEdit(shown(value));
        line->setPlaceholderText(qs(field.standard));
        line->setCursorPosition(0);
        connect(line, &QLineEdit::editingFinished, this, [this, line, field, path, before = shown(value)] {
            const auto text = line->text().trimmed();
            if (text == before) return;
            const auto now = text.isEmpty() ? Outcome<Json>(Json()) : typed(field, text);
            // A table that cannot be read goes on as text, and the check of the command says what is wrong.
            change_later(path, now ? now.value() : Json(text.toStdString()));
        });
        widget = line;
    }
    widget->setObjectName(qs(path));
    widget->setAccessibleName(plain(field.name));
    widget->setToolTip(qs(field.help));
    auto* row = new QHBoxLayout;
    row->setSpacing(scaled(8));
    auto* text = new QLabel(plain(field.name));
    text->setFixedWidth(scaled(88));
    text->setWordWrap(true);
    text->setBuddy(widget);
    row->addWidget(text);
    row->addWidget(widget, 1);
    rows_->addLayout(row);
}

}  // namespace matrix::desktop
