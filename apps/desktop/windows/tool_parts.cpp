#include "apps/desktop/windows/tool_parts.hpp"

#include <QDialogButtonBox>
#include <QPushButton>
#include <QScrollArea>
#include <QSplitter>
#include <QVBoxLayout>

#include "apps/desktop/layout.hpp"
#include "apps/desktop/text.hpp"
#include "core/files/yaml.hpp"

namespace matrix::desktop {
namespace {

QString shown(const Json& value) {
    if (value.is_null()) return {};
    return value.is_string() ? qs(value.get<std::string>())
                             : qs(value.is_structured() ? yaml::write_short(value) : value.dump());
}

}  // namespace

ToolParts::ToolParts(SessionLink& link, const std::string& tool, std::vector<Place> places, QWidget* parent)
    : QDialog(parent),
      link_(link),
      tool_(tool),
      places_(std::move(places)),
      place_(new QComboBox),
      words_(new QLineEdit),
      list_(new QListWidget),
      help_(new QLabel),
      note_(new QLabel),
      form_place_(new QWidget) {
    setObjectName("tool_parts");
    setWindowTitle(tr("Everything in %1").arg(qs(tool)));
    resize(scaled(820), scaled(560));
    auto* rows = new QVBoxLayout(this);
    auto* top = new QHBoxLayout;
    place_->setObjectName("place");
    place_->setAccessibleName(tr("Where it goes"));
    for (const auto& one : places_) place_->addItem(one.label);
    words_->setObjectName("words");
    words_->setPlaceholderText(tr("Search names and help"));
    words_->setClearButtonEnabled(true);
    top->addWidget(new QLabel(tr("Put it into")));
    top->addWidget(place_, 1);
    top->addWidget(words_, 1);
    rows->addLayout(top);

    auto* sides = new QSplitter;
    list_->setObjectName("parts");
    list_->setAccessibleName(tr("Parts of the tool"));
    sides->addWidget(list_);
    auto* right = new QWidget;
    auto* column = new QVBoxLayout(right);
    help_->setWordWrap(true);
    column->addWidget(help_);
    column->addWidget(form_place_);
    new QVBoxLayout(form_place_);
    column->addStretch();
    auto* area = new QScrollArea;
    area->setWidgetResizable(true);
    area->setWidget(right);
    sides->addWidget(area);
    sides->setStretchFactor(1, 1);
    rows->addWidget(sides, 1);
    note_->setObjectName("note");
    note_->setWordWrap(true);
    rows->addWidget(note_);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close);
    auto* use = buttons->addButton(tr("Use it"), QDialogButtonBox::ApplyRole);
    use->setObjectName("use");
    use->setProperty("main", true);
    rows->addWidget(buttons);
    connect(use, &QPushButton::clicked, this, &ToolParts::put);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(words_, &QLineEdit::textChanged, this, &ToolParts::search);
    connect(place_, &QComboBox::currentIndexChanged, this, &ToolParts::search);
    connect(list_, &QListWidget::currentItemChanged, this, [this](QListWidgetItem* now) {
        if (now != nullptr) show_part(now->data(Qt::UserRole).toString());
    });
    search();
}

Outcome<Json> ToolParts::ask(const std::string& command, const Json& inputs) {
    const auto answer = link_.session().execute({command, inputs});
    if (answer) return answer.value().value;
    note_->setText(qs(answer.problem().text + ". " + answer.problem().fix));
    return answer.problem();
}

void ToolParts::search() {
    list_->clear();
    note_->clear();
    const auto place = static_cast<std::size_t>(std::max(0, place_->currentIndex()));
    Json inputs{{"tool", tool_}, {"count", 1000}};
    if (place < places_.size() && !places_[place].kind.empty()) inputs["kind"] = places_[place].kind;
    if (const auto words = words_->text().trimmed(); !words.isEmpty()) inputs["words"] = words.toStdString();
    const auto found = ask(inputs.contains("words") ? "SearchTools" : "DescribeTool", inputs);
    if (!found) return;
    for (const auto& one : found.value()["features"]) {
        const auto kind = one["kind"].get<std::string>(), name = one["name"].get<std::string>();
        if (kind == "function") continue;
        auto* row = new QListWidgetItem(qs(name) + "  (" + qs(kind) + ")", list_);
        row->setData(Qt::UserRole, qs(kind + "/" + name));
        row->setToolTip(qs(one.value("help", "")));
    }
}

void ToolParts::show_part(const QString& name) {
    const auto about = ask("DescribeTool", {{"tool", tool_}, {"feature", name.toStdString()}});
    if (!about) return;
    part_ = about.value();
    help_->setText(qs(part_.value("help", "")));
    delete form_;
    fields_.clear();
    form_ = new QWidget;
    auto* rows = new QFormLayout(form_);
    for (const auto& setting : part_["settings"]) {
        const auto key = setting["name"].get<std::string>();
        auto* line = new QLineEdit;
        line->setObjectName(qs(key));
        line->setPlaceholderText(shown(setting.value("standard", Json())));
        const auto help =
            qs(setting.value("help", "")) + "\n" + tr("Kind: %1").arg(qs(setting.value("type", "")));
        line->setToolTip(help);
        rows->addRow(qs(key), line);
        fields_[key] = line;
    }
    form_place_->layout()->addWidget(form_);
}

void ToolParts::put() {
    const auto place = static_cast<std::size_t>(std::max(0, place_->currentIndex()));
    if (!part_.contains("name") || place >= places_.size()) {
        note_->setText(tr("Choose a part first."));
        return;
    }
    Json value{{"type", part_["name"]}};
    for (const auto& [name, line] : fields_) {
        const auto text = line->text().trimmed().toStdString();
        if (text.empty()) continue;
        const auto read = yaml::read(text, name);
        value[name] = read ? read.value() : Json(text);
    }
    const auto& target = places_[place];
    link_.run({"SetValue", {{"item", target.item}, {"name", target.path}, {"value", value}}},
              [this](const Outcome<Result>& done) {
                  note_->setText(done ? tr("Done. It is in the settings of the item.")
                                      : qs(done.problem().text + ". " + done.problem().fix));
              });
}

}  // namespace matrix::desktop
