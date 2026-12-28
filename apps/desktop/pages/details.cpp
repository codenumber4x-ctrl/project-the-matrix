#include "apps/desktop/pages/details.hpp"

#include <QCheckBox>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollBar>
#include <QTimer>
#include <algorithm>

#include "apps/desktop/forms/schema_form.hpp"
#include "apps/desktop/icons.hpp"
#include "apps/desktop/layout.hpp"
#include "apps/desktop/text.hpp"
#include "apps/desktop/view/load_shapes.hpp"
#include "core/files/yaml.hpp"
#include "core/pictures/picture.hpp"
#include "core/project/model.hpp"

namespace matrix::desktop {

namespace {

QLabel* label(const QString& text, const char* role) {
    auto* one = new QLabel(text);
    one->setProperty("role", role);
    one->setWordWrap(true);
    one->setTextInteractionFlags(Qt::TextSelectableByMouse);
    return one;
}

QString as_text(const Json& value) {
    if (value.is_string()) return qs(value.get<std::string>());
    if (value.is_number_float()) return QString::number(value.get<double>(), 'g', 5);
    if (value.is_boolean()) return value.get<bool>() ? Details::tr("Yes") : Details::tr("No");
    if (value.is_array()) {
        QStringList parts;
        for (const auto& one : value) parts << as_text(one);
        return parts.join(", ");
    }
    return qs(value.dump());
}

/// The other way round, for what the user typed. Text in the place of a number stays text, such as "2 mm".
Json from_text(const QString& text, const Json& before) {
    if (before.is_array()) {
        Json list = Json::array();
        const QStringList parts = text.split(',');
        for (int i = 0; i < parts.size(); ++i) {
            const auto at = static_cast<std::size_t>(i);
            list.push_back(from_text(parts[i].trimmed(), at < before.size() ? before[at] : Json("")));
        }
        return list;
    }
    if (before.is_boolean() && (text == Details::tr("Yes") || text == Details::tr("No")))
        return text == Details::tr("Yes");
    if (before.is_string()) return text.toStdString();
    const Json value = Json::parse(text.toStdString(), nullptr, false);
    return value.is_discarded() ? Json(text.toStdString()) : value;
}

/// Kinds of files that have a form with all their fields.
const validation::Field* schema_of(const std::string& kind) {
    return kind == "camera" ? &pictures::setup_fields() : nullptr;
}

/// Keys that say where something is or was, not how it is set.
bool is_technical(const std::string& key) {
    return key.find("sha") != std::string::npos || key == "file" || key == "surface" || key == "source" ||
           key == "format" || key == "original" || key.starts_with("original_") ||
           key.ends_with("fingerprint");
}

}  // namespace

Details::Details(SessionLink& link, Selection& selection, QWidget* parent)
    : QScrollArea(parent), link_(link), selection_(selection), page_(&all_pages().front()) {
    setObjectName("details");
    setAccessibleName(tr("Details"));
    setWidgetResizable(true);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    connect(&selection, &Selection::changed, this, &Details::refresh);
    connect(&link, &SessionLink::changed, this, &Details::refresh);
    connect(&link, &SessionLink::jobs_changed, this, &Details::update_progress);
    connect(&link, &SessionLink::failed, this, &Details::refresh);
}

void Details::show_page(const Page& page) {
    page_ = &page;
    refresh();
}

void Details::add_heading(const QString& text) {
    auto* row = new QHBoxLayout;
    row->setContentsMargins(0, scaled(8), 0, 0);
    auto* line = new QFrame;
    line->setProperty("role", "line");
    row->addWidget(label(text, "group"));
    row->addWidget(line, 1);
    static_cast<QLabel*>(row->itemAt(0)->widget())->setWordWrap(false);
    column_->addLayout(row);
}

void Details::add_text(const QString& text, const char* role) { column_->addWidget(label(text, role)); }

void Details::add_button(const Action& action) {
    auto* button = new QPushButton(action.label);
    button->setProperty("main", action.main);
    button->setEnabled(can_run(action));
    button->setToolTip(button->isEnabled() ? action.tip : tr("This comes in a later version."));
    connect(button, &QPushButton::clicked, this, [this, action] { emit wanted(action); });
    column_->addWidget(button);
}

void Details::add_row(const QString& name, QWidget* field) {
    auto* row = new QBoxLayout(text_scale() > 1.5 ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight);
    row->setSpacing(scaled(8));
    auto* text = new QLabel(name);
    text->setBuddy(field);
    text->setFixedWidth(text_scale() > 1.5 ? scaled(220) : scaled(88));
    text->setWordWrap(true);
    field->setAccessibleName(name);
    row->addWidget(text);
    row->addWidget(field, 1);
    column_->addLayout(row);
}

void Details::add_state() {
    state_ = page_->later ? PageState::kEmpty : show_state(*page_, link_);
    const Job* failure = link_.last_failure();
    if (state_ == PageState::kBusy) {
        for (const auto& job : link_.jobs()) {
            if (job->state != Job::State::kRunning) continue;
            add_heading(tr("Progress"));
            auto* text = label({}, "hint");
            auto* bar = new QProgressBar;
            bar->setAccessibleName(job->label);
            column_->addWidget(text);
            column_->addWidget(bar);
            bars_[job->number] = {text, bar};
            auto* stop = new QPushButton(tr("Cancel"));
            connect(stop, &QPushButton::clicked, this, [this, number = job->number] { link_.stop(number); });
            column_->addWidget(stop);
        }
    } else if ((state_ == PageState::kError || state_ == PageState::kMissingTool) && failure) {
        const bool tool = state_ == PageState::kMissingTool;
        add_heading(tool ? tr("A tool is missing") : tr("What happened"));
        add_text((tool ? "" : "✕ ") + qs(failure->problem.text), tool ? "warn" : "bad");
        add_heading(tr("What to do"));
        add_text(qs(failure->problem.fix), "hint");
        if (tool) add_button({tr("Open the tool manager"), "@tools", {}, true});
        Action again{
            tr("Try again with other values"), qs(failure->command.name), {}, !tool, failure->command.inputs};
        add_button(again);
        auto* close = new QPushButton(tr("Close this message"));
        connect(close, &QPushButton::clicked, this, [this] { link_.clear_failure(); });
        column_->addWidget(close);
    } else if (state_ == PageState::kEmpty) {
        add_heading(page_->empty_title);
        add_text(page_->empty_text, "hint");
        for (const auto& action : page_->empty_actions) add_button(action);
    }
}

void Details::update_progress() {
    // The panel stays as it is while only numbers change, so that Cancel can be pressed.
    std::size_t running = 0;
    for (const auto& job : link_.jobs()) {
        if (job->state != Job::State::kRunning) continue;
        ++running;
        const auto found = bars_.find(job->number);
        if (found == bars_.end()) continue;
        found->second.text->setText(job->label + (job->text.isEmpty() ? QString() : ": " + job->text));
        found->second.bar->setRange(0, job->share < 0 ? 0 : 100);
        found->second.bar->setValue(static_cast<int>(job->share * 100));
    }
    const PageState now = page_->later ? PageState::kEmpty : show_state(*page_, link_);
    if (now != state_ || (now == PageState::kBusy && running != bars_.size())) refresh();
}

void Details::add_setting(const Item& item, const std::string& path, const Json& value) {
    const std::string key = path.substr(path.rfind('.') + 1);
    if (!all_settings_ && is_technical(key)) return;
    const bool plain_list = value.is_array() && std::none_of(value.begin(), value.end(), [](const Json& one) {
                                return one.is_structured();
                            });
    if (value.is_array() && !plain_list) {
        for (std::size_t i = 0; i < value.size(); ++i)
            add_setting(item, path + "[" + std::to_string(i) + "]", value[i]);
        return;
    }
    if (value.is_object()) {
        // {value: 19.9 GPa, source: ...} is one setting that knows where it comes from.
        if (value.contains("value")) {
            add_setting(item, path + ".value", value["value"]);
            if (all_settings_ && value.contains("source"))
                add_text(tr("Source: %1").arg(as_text(value["source"])), "hint");
            return;
        }
        // A condition or step begins with what it is, so that the next lines are clear.
        if (path.ends_with(']')) {
            for (const char* start : {"id", "kind"}) {
                if (value.contains(start)) add_text(plain(as_text(value[start]).toStdString()), "hint");
            }
        } else if (path.find('.') != std::string::npos) {
            add_text(plain(key), "hint");
        }
        for (const auto& [name, inner] : value.items()) add_setting(item, path + "." + name, inner);
        return;
    }
    const std::string shown = path.ends_with(".value") ? path.substr(0, path.size() - 6) : path;
    auto* field = new QLineEdit(as_text(value));
    field->setObjectName(qs(path));
    field->setToolTip(qs(path));
    field->setCursorPosition(0);
    // What the program, a mesher, or a solver found out is not for typing.
    const bool found_out = item.kind == "mesh" || project::is_result(item.kind) ||
                           (item.kind == "part" && path != "kind" && path != "source" && path != "licence");
    field->setReadOnly(found_out || !find_command("SetValue") || is_technical(key));
    connect(field, &QLineEdit::editingFinished, this, [this, field, id = item.id, path, value] {
        const QString text = field->text();
        if (field->isReadOnly() || text == as_text(value)) return;
        const Json now = from_text(text, value);
        // The answer rebuilds this panel, so it runs after the field is done.
        QTimer::singleShot(0, this, [this, id, path, now] {
            link_.run({"SetValue", {{"item", id}, {"name", path}, {"value", now}}});
        });
    });
    add_row(label_of(shown.substr(shown.rfind('.') + 1)), field);
}

void Details::add_item(const Item& item) {
    if (item.state != "ok" && !item.note.empty()) {
        add_heading(look_of(item.state).word);
        add_text(qs(item.note), item.state == "failed" ? "bad" : "warn");
    }
    add_heading(plain(item.kind));
    auto* name = new QLineEdit(qs(item.name));
    name->setObjectName("item_name");
    name->setCursorPosition(0);
    connect(name, &QLineEdit::editingFinished, this, [this, name, item] {
        const std::string now = name->text().trimmed().toStdString();
        if (now.empty() || now == item.name) return;
        QTimer::singleShot(
            0, this, [this, item, now] { link_.run({"RenameItem", {{"item", item.id}, {"name", now}}}); });
    });
    add_row(tr("Name"), name);
    if (!item.tags.empty()) {
        QStringList tags;
        for (const auto& tag : item.tags) tags << qs(tag);
        auto* field = new QLineEdit(tags.join(", "));
        field->setReadOnly(true);
        add_row(tr("Tags"), field);
    }
    auto* left_out = new QCheckBox(tr("Leave it out of every study"));
    left_out->setObjectName("suppressed");
    left_out->setChecked(item.suppressed);
    left_out->setEnabled(find_command("SuppressItem") != nullptr);
    connect(left_out, &QCheckBox::clicked, this, [this, id = item.id](bool on) {
        QTimer::singleShot(0, this,
                           [this, id, on] { link_.run({"SuppressItem", {{"item", id}, {"on", on}}}); });
    });
    column_->addWidget(left_out);
    if (!item.settings.empty()) {
        add_heading(item.kind == "mesh" ? tr("What was made") : tr("Settings"));
        for (const auto& [key, value] : item.settings.items()) add_setting(item, key, value);
    }
    add_file_values(item);
    if (!all_settings_) return;
    auto* file = new QLineEdit(qs(item.file));
    file->setReadOnly(true);
    add_row(tr("File"), file);
    auto* id = new QLineEdit(qs(item.id));
    id->setReadOnly(true);
    add_row(tr("ID"), id);
}

/// A study or material is a text file, and its values can be changed here like any other.
void Details::add_file_values(const Item& item) {
    if (!item.file.ends_with(".yaml")) return;
    const auto text = link_.session().text(item.file);
    const auto values = text ? yaml::read(text.value(), item.file) : Outcome<Json>(text.problem());
    if (!values || !values.value().is_object()) return;
    if (const auto* schema = schema_of(item.kind)) {
        column_->addWidget(
            new SchemaForm(*schema, values.value(), all_settings_,
                           [this, id = item.id](const std::string& path, const Json& value) {
                               if (value.is_null()) {
                                   link_.run({"DeleteItem", {{"item", id + "." + path}}});
                               } else {
                                   link_.run({"SetValue", {{"item", id}, {"name", path}, {"value", value}}});
                               }
                           }));
        return;
    }
    for (const auto& [key, value] : values.value().items()) {
        if (value.is_structured()) {
            add_heading(plain(key));
            add_setting(item, key, value);
        } else if (key != "format" && key != item.kind) {
            add_setting(item, key, value);
        }
    }
}

void Details::refresh() {
    // Someone who types keeps the field. The next change shows the rest.
    const auto* typing = qobject_cast<QLineEdit*>(focusWidget());
    if (typing && typing->hasFocus() && typing->isModified() && isAncestorOf(typing)) return;
    auto* body = new QWidget;
    body->setObjectName("body");
    column_ = new QVBoxLayout(body);
    bars_.clear();
    column_->setContentsMargins(scaled(12), scaled(10), scaled(12), scaled(12));
    column_->setSpacing(scaled(8));

    std::vector<Item> chosen;
    for (const auto& id : selection_.ids()) {
        if (auto item = link_.session().find(id.toStdString())) chosen.push_back(item.value());
    }
    QString title = tr("Nothing selected");
    QString under = link_.session().is_open() ? tr("Choose an item in the outline or the 3D view")
                                              : tr("No project is open");
    if (chosen.size() == 1) {
        title = qs(chosen.front().name);
        const auto tissue = tissue_of(chosen.front());
        under = plain(chosen.front().kind) + (tissue.empty() ? QString() : ", " + qs(tissue));
    } else if (chosen.size() > 1) {
        title = tr("%1 items").arg(chosen.size());
        under = tr("Actions work on all of them");
    }
    auto* name = label(title, "name");
    name->setObjectName("details_name");
    column_->addWidget(name);
    add_text(under, "hint");
    if (chosen.size() == 1) {
        auto* row = new QHBoxLayout;
        auto* depth = new QComboBox;
        depth->addItems({tr("Guided settings"), tr("All settings")});
        depth->setCurrentIndex(all_settings_ ? 1 : 0);
        depth->setAccessibleName(tr("How much to show"));
        connect(depth, &QComboBox::activated, this, [this](int index) {
            all_settings_ = index == 1;
            QTimer::singleShot(0, this, &Details::refresh);
        });
        auto* raw = new QPushButton(tr("Raw file"));
        raw->setToolTip(tr("Shows the file of this item as it is."));
        raw->setEnabled(!chosen.front().file.empty());
        connect(raw, &QPushButton::clicked, this,
                [this, id = qs(chosen.front().id)] { emit raw_wanted(id); });
        row->addWidget(depth, 1);
        row->addWidget(raw, 1);
        column_->addLayout(row);
    }
    add_state();
    if (chosen.size() == 1) add_item(chosen.front());
    if (chosen.size() > 1) {
        add_heading(tr("Selected"));
        QStringList names;
        for (std::size_t i = 0; i < chosen.size() && i < 12; ++i) names << qs(chosen[i].name);
        if (chosen.size() > 12) names << tr("and %1 more").arg(chosen.size() - 12);
        add_text(names.join('\n'), "hint");
    }
    column_->addStretch(1);
    if (state_ == PageState::kBusy) update_progress();
    const int place = verticalScrollBar()->value();
    setWidget(body);
    verticalScrollBar()->setValue(place);
}

}  // namespace matrix::desktop
