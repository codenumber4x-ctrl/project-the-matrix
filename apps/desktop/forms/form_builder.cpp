#include "apps/desktop/forms/form_builder.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QCompleter>
#include <QDoubleValidator>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QIntValidator>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <algorithm>
#include <set>

#include "apps/desktop/forms/unit_field.hpp"
#include "apps/desktop/icons.hpp"
#include "apps/desktop/layout.hpp"
#include "apps/desktop/text.hpp"

namespace matrix::desktop {

namespace {

QString as_text(const Json& value) {
    if (value.is_null()) return {};
    return value.is_string() ? qs(value.get<std::string>()) : qs(value.dump());
}

Json from_text(const QString& text) {
    return text.trimmed().isEmpty() ? Json() : Json(text.trimmed().toStdString());
}

}  // namespace

std::string kind_wanted(const InputInfo& input) {
    for (const char* kind : {"part", "mesh", "material", "study", "run", "view", "camera", "room"}) {
        if (input.name.starts_with(kind)) return kind;
    }
    if (input.name == "a" || input.name == "b") return "region";  // of a contact
    return input.name == "muscle" ? "part" : "";
}

Form::Form(const CommandInfo& info, const Session& session, const QStringList& chosen, const Json& preset,
           QWidget* parent)
    : QWidget(parent), session_(session), command_(info.name), rows_(new QFormLayout(this)) {
    setObjectName("body");
    rows_->setContentsMargins(0, 0, 0, 0);
    rows_->setVerticalSpacing(scaled(8));
    rows_->setHorizontalSpacing(scaled(12));
    rows_->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);
    rows_->setRowWrapPolicy(text_scale() > 1.5 ? QFormLayout::WrapAllRows : QFormLayout::DontWrapRows);
    for (const auto& input : info.inputs) add(input);
    take_selection(chosen);
    for (auto& field : fields_) {
        if (preset.contains(field.info.name)) field.write(preset[field.info.name]);
    }
}

void Form::add(const InputInfo& input) {
    Field field;
    field.info = input;
    if (input.kind == "flag") {
        make_flag(field);
    } else if (input.kind == "choice") {
        make_choice(field);
    } else if (input.kind == "item") {
        make_item(field);
    } else if (input.kind == "items") {
        make_items(field);
    } else if (input.kind == "path" || input.kind == "paths") {
        make_path(field);
    } else if (input.kind == "table") {
        make_table(field);
    } else if (input.kind == "whole" || input.kind == "number") {
        make_number(field);
    } else if (dimension_named(input.kind)) {
        make_quantity(field);
    } else {
        make_text(field);
    }
    const QString name = plain(input.name);
    field.widget->setObjectName(qs(input.name));
    field.widget->setAccessibleName(name);
    field.widget->setAccessibleDescription(qs(input.help));
    field.widget->setToolTip(qs(input.help));
    auto* label = new QLabel(input.required ? name : name + tr(" (optional)"));
    label->setToolTip(qs(input.help));
    label->setBuddy(field.widget);
    auto* cell = new QWidget;
    auto* column = new QVBoxLayout(cell);
    column->setContentsMargins(0, 0, 0, 0);
    column->setSpacing(scaled(2));
    column->addWidget(field.widget);
    field.note = new QLabel(qs(input.help));
    field.note->setProperty("role", "hint");
    field.note->setWordWrap(true);
    column->addWidget(field.note);
    rows_->addRow(label, cell);
    if (auto* unit = qobject_cast<UnitField*>(field.widget)) {
        connect(unit, &UnitField::checked, field.note,
                [note = field.note, help = qs(input.help)](const QString& mistake) {
                    note->setProperty("role", mistake.isEmpty() ? "hint" : "bad");
                    note->setText(mistake.isEmpty() ? help : mistake);
                    note->style()->unpolish(note);
                    note->style()->polish(note);
                });
    }
    if (!input.standard.is_null()) field.write(input.standard);
    fields_.push_back(std::move(field));
}

void Form::make_text(Field& field) {
    auto* line = new QLineEdit;
    field.widget = line;
    field.read = [line] { return from_text(line->text()); };
    field.write = [line](const Json& value) { line->setText(as_text(value)); };
}

void Form::make_quantity(Field& field) {
    auto* line = new UnitField(*dimension_named(field.info.kind), !field.info.required);
    field.widget = line;
    field.read = [line] { return from_text(line->text()); };
    field.write = [line](const Json& value) { line->setText(as_text(value)); };
    field.mistake = [line] { return line->mistake(); };
}

void Form::make_number(Field& field) {
    auto* line = new QLineEdit;
    const bool whole = field.info.kind == "whole";
    if (whole) {
        line->setValidator(new QIntValidator(line));
    } else {
        auto* check = new QDoubleValidator(line);
        check->setLocale(QLocale::c());
        line->setValidator(check);
    }
    field.widget = line;
    field.read = [line, whole]() -> Json {
        if (line->text().trimmed().isEmpty()) return {};
        return whole ? Json(line->text().toInt()) : Json(line->text().toDouble());
    };
    field.write = [line](const Json& value) { line->setText(as_text(value)); };
}

void Form::make_flag(Field& field) {
    auto* box = new QCheckBox(tr("Yes"));
    field.widget = box;
    field.read = [box] { return Json(box->isChecked()); };
    field.write = [box](const Json& value) { box->setChecked(value.is_boolean() && value.get<bool>()); };
}

void Form::make_choice(Field& field) {
    auto* box = new QComboBox;
    if (!field.info.required && field.info.standard.is_null()) box->addItem(tr("Automatic"), QString());
    for (const auto& choice : field.info.choices) box->addItem(plain(choice), qs(choice));
    field.widget = box;
    field.read = [box] { return from_text(box->currentData().toString()); };
    field.write = [box](const Json& value) {
        const int row = box->findData(as_text(value));
        if (row >= 0) box->setCurrentIndex(row);
    };
}

void Form::make_item(Field& field) {
    auto* box = new QComboBox;
    const std::string kind = kind_wanted(field.info);
    if (!field.info.required) box->addItem(tr("None"), QString());
    for (const auto& item : session_.items()) {
        if (!kind.empty() && item.kind != kind) continue;
        box->addItem(state_icon(item.state), qs(item.name), qs(item.id));
    }
    box->setEditable(true);
    box->setInsertPolicy(QComboBox::NoInsert);
    box->completer()->setFilterMode(Qt::MatchContains);
    box->completer()->setCompletionMode(QCompleter::PopupCompletion);
    field.widget = box;
    field.read = [box] {
        const int row = box->findText(box->currentText());
        return from_text(row >= 0 ? box->itemData(row).toString() : box->currentText());
    };
    field.write = [box](const Json& value) {
        const int row = box->findData(as_text(value));
        if (row >= 0) box->setCurrentIndex(row);
    };
    if (box->count() == 0) {
        field.mistake = [kind] {
            return kind.empty() ? tr("The project has nothing to choose")
                                : tr("The project has no %1 yet").arg(qs(kind));
        };
    }
}

void Form::make_items(Field& field) {
    auto* list = new QListWidget;
    for (const auto& item : session_.items()) {
        auto* row = new QListWidgetItem(state_icon(item.state), qs(item.name), list);
        row->setData(Qt::UserRole, qs(item.id));
        row->setCheckState(Qt::Unchecked);
    }
    list->setMaximumHeight(scaled(150));
    field.widget = list;
    field.read = [list]() -> Json {
        Json ids = Json::array();
        for (int i = 0; i < list->count(); ++i) {
            if (list->item(i)->checkState() == Qt::Checked) {
                ids.push_back(list->item(i)->data(Qt::UserRole).toString().toStdString());
            }
        }
        return ids.empty() ? Json() : ids;
    };
    field.write = [list](const Json& value) {
        std::set<std::string> ids;
        if (value.is_string()) ids.insert(value.get<std::string>());
        if (value.is_array()) ids = value.get<std::set<std::string>>();
        for (int i = 0; i < list->count(); ++i) {
            auto* row = list->item(i);
            const bool in = ids.contains(row->data(Qt::UserRole).toString().toStdString());
            row->setCheckState(in ? Qt::Checked : Qt::Unchecked);
            if (in) list->scrollToItem(row);
        }
    };
}

void Form::make_path(Field& field) {
    auto* cell = new QWidget;
    auto* row = new QHBoxLayout(cell);
    row->setContentsMargins(0, 0, 0, 0);
    auto* line = new QLineEdit;
    auto* browse = new QPushButton(tr("Browse..."));
    row->addWidget(line, 1);
    row->addWidget(browse);
    cell->setFocusProxy(line);
    const std::string& name = field.info.name;
    const bool writes = name == "target" || name == "output" || (command_ == "NewProject" && name == "path");
    const bool several = field.info.kind == "paths";
    const bool folder = name == "folder" || command_ == "OpenProject" || command_ == "FindMissingFiles";
    connect(browse, &QPushButton::clicked, this, [this, line, writes, folder, several] {
        // Not exec: nothing may wait for an answer while the rest stands still.
        auto* dialog = new QFileDialog(this, tr("Choose"), line->text());
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        dialog->setFileMode(folder    ? QFileDialog::Directory
                            : writes  ? QFileDialog::AnyFile
                            : several ? QFileDialog::ExistingFiles
                                      : QFileDialog::ExistingFile);
        if (writes) dialog->setAcceptMode(QFileDialog::AcceptSave);
        connect(dialog, &QFileDialog::filesSelected, line, [line](const QStringList& files) {
            Json list = Json::array();
            for (const auto& file : files) list.push_back(file.toStdString());
            line->setText(files.size() == 1 ? files.front() : qs(list.dump()));
        });
        dialog->open();
    });
    field.widget = cell;
    field.read = [line, several] {
        const Json list = Json::parse(several ? line->text().toStdString() : "", nullptr, false);
        return list.is_array() ? list : from_text(line->text());
    };
    field.write = [line](const Json& value) { line->setText(as_text(value)); };
}

void Form::make_table(Field& field) {
    auto* text = new QPlainTextEdit;
    text->setProperty("role", "code");
    text->setMaximumHeight(scaled(120));
    text->setTabChangesFocus(true);
    text->setPlaceholderText(R"({"name": "value"})");
    field.widget = text;
    field.read = [text]() -> Json {
        const auto written = text->toPlainText().trimmed().toStdString();
        if (written.empty()) return {};
        const Json value = Json::parse(written, nullptr, false);
        return value.is_discarded() ? Json(written) : value;
    };
    field.write = [text](const Json& value) { text->setPlainText(qs(value.dump(2))); };
    field.mistake = [text] {
        const auto written = text->toPlainText().trimmed().toStdString();
        const bool good = written.empty() || Json::accept(written);
        return good ? QString() : tr("This is not a table. Write it like {\"name\": \"value\"}");
    };
}

Json Form::values() const {
    Json found = Json::object();
    for (const auto& field : fields_) {
        const Json value = field.read();
        if (!value.is_null()) found[field.info.name] = value;
    }
    return found;
}

QString Form::check() {
    for (const auto& field : fields_) {
        QString mistake = field.mistake ? field.mistake() : QString();
        if (mistake.isEmpty() && field.info.required && field.read().is_null())
            mistake = tr("This is needed");
        if (mistake.isEmpty()) continue;
        field.widget->setFocus();
        return plain(field.info.name) + ": " + mistake;
    }
    return {};
}

bool Form::asks_for_items() const {
    return std::any_of(fields_.begin(), fields_.end(), [](const Field& field) {
        return field.info.kind == "item" || field.info.kind == "items";
    });
}

void Form::take_selection(const QStringList& chosen) {
    // Two fields that ask for one item each, such as both sides of a contact, get one selected item each.
    std::set<std::string> used;
    for (auto& field : fields_) {
        const bool many = field.info.kind == "items";
        if (!many && field.info.kind != "item") continue;
        Json fitting = Json::array();
        for (const auto& id : chosen) {
            const auto item = session_.find(id.toStdString());
            if (!item || used.contains(item.value().id)) continue;
            const std::string kind = kind_wanted(field.info);
            if (kind.empty() || item.value().kind == kind) fitting.push_back(item.value().id);
        }
        if (fitting.empty()) continue;
        field.write(many ? fitting : fitting.front());
        if (!many) used.insert(fitting.front().get<std::string>());
    }
}

}  // namespace matrix::desktop
