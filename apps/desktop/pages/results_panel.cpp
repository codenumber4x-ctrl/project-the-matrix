#include "apps/desktop/pages/results_panel.hpp"

#include <pqPipelineBrowserWidget.h>
#include <pqPropertiesPanel.h>

#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QPushButton>
#include <QVBoxLayout>

#include "apps/desktop/layout.hpp"
#include "apps/desktop/text.hpp"

namespace matrix::desktop {

namespace {

QWidget* heading(const QString& text) {
    auto* cell = new QWidget;
    auto* row = new QHBoxLayout(cell);
    row->setContentsMargins(0, scaled(6), 0, 0);
    auto* name = new QLabel(text);
    name->setProperty("role", "group");
    auto* line = new QFrame;
    line->setProperty("role", "line");
    row->addWidget(name);
    row->addWidget(line, 1);
    return cell;
}

}  // namespace

ResultsPanel::ResultsPanel(ResultsView& view, QWidget* parent)
    : QWidget(parent),
      view_(view),
      name_(new QLabel),
      under_(new QLabel),
      depth_(new QStackedWidget),
      value_(new QComboBox),
      part_(new QComboBox),
      map_(new QComboBox),
      moved_(new QComboBox),
      range_(new QLineEdit) {
    auto* column = new QVBoxLayout(this);
    column->setContentsMargins(scaled(12), scaled(10), scaled(12), scaled(8));
    column->setSpacing(scaled(8));
    name_->setProperty("role", "name");
    under_->setProperty("role", "hint");
    for (auto* text : {name_, under_}) {
        text->setWordWrap(true);
        column->addWidget(text);
    }
    auto* top = new QHBoxLayout;
    auto* how = new QComboBox;
    how->setAccessibleName(tr("How much to show"));
    how->addItems({tr("Guided settings"), tr("All settings")});
    how->setToolTip(tr("All settings shows every property that ParaView has for the chosen filter."));
    auto* raw = new QPushButton(tr("Raw file"));
    connect(raw, &QPushButton::clicked, this, &ResultsPanel::raw_wanted);
    top->addWidget(how, 1);
    top->addWidget(raw, 1);
    column->addLayout(top);
    column->addWidget(heading(tr("Filters")));
    auto* chain = view_.pipeline();
    chain->setAccessibleName(tr("Filters"));
    chain->setToolTip(
        tr("The run and its filters. New filters work on the chosen line. The eye shows or hides it."));
    chain->setMinimumHeight(scaled(96));
    chain->setMaximumHeight(scaled(150));
    column->addWidget(chain);

    auto* guided = new QWidget;
    guided->setObjectName("body");
    auto* inner = new QVBoxLayout(guided);
    inner->setContentsMargins(0, 0, 0, 0);
    inner->setSpacing(scaled(8));
    inner->addWidget(heading(tr("Colour")));
    const auto add = [&](const QString& name, QWidget* field, const QString& tip, QFormLayout* rows) {
        auto* text = new QLabel(name);
        text->setBuddy(field);
        text->setMinimumWidth(scaled(64));
        field->setAccessibleName(name);
        // A long name must not push the panel wider than it is.
        field->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
        field->setToolTip(tip);
        rows->addRow(text, field);
    };
    auto* rows = new QFormLayout;
    rows_ = rows;
    rows->setVerticalSpacing(scaled(8));
    rows->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    range_->setReadOnly(true);
    // Even maps only. A rainbow makes edges that are not in the values.
    map_->addItem("Viridis", "Viridis");
    map_->addItem("Cividis", "Cividis");
    map_->addItem("Inferno", "Inferno");
    map_->addItem(tr("Blue to red, for values around 0"), "Cool to Warm (Extended)");
    add(tr("Value"), value_, tr("What the colour shows."), rows);
    add(tr("Part"), part_, tr("One direction of the value, or its overall size."), rows);
    add(tr("Range"), range_, tr("Smallest and largest value in the whole result."), rows);
    add(tr("Colours"), map_, tr("Each step of the value looks equally large, also for colour-blind users."),
        rows);
    inner->addLayout(rows);
    inner->addWidget(heading(tr("Movement")));
    auto* second = new QFormLayout;
    second->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    moved_->setEditable(true);
    moved_->setInsertPolicy(QComboBox::NoInsert);
    moved_->addItems({tr("Not moved"), tr("True size"), "2 ×", "5 ×", "10 ×", "20 ×", "50 ×"});
    moved_->setCurrentIndex(1);
    add(tr("Shown"), moved_, tr("How many times larger the movement is drawn. Type any number."), second);
    inner->addLayout(second);
    inner->addStretch(1);
    auto* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setWidget(guided);
    depth_->addWidget(scroll);
    depth_->addWidget(view_.properties());
    column->addWidget(depth_, 1);

    connect(how, &QComboBox::currentIndexChanged, depth_, &QStackedWidget::setCurrentIndex);
    connect(&view_, &ResultsView::filter_added, this, [how] { how->setCurrentIndex(1); });
    connect(value_, &QComboBox::activated, this, [this] {
        show_parts();
        draw();
    });
    connect(part_, &QComboBox::activated, this, &ResultsPanel::draw);
    connect(map_, &QComboBox::activated, this, [this] { view_.set_colours(map_->currentData().toString()); });
    connect(moved_, &QComboBox::currentTextChanged, this, [this](const QString& text) {
        bool good = false;
        const double factor = QString(text).remove("×").trimmed().toDouble(&good);
        if (text == tr("Not moved")) view_.set_deform(0);
        if (text == tr("True size")) view_.set_deform(1);
        if (good) view_.set_deform(factor);
    });
}

void ResultsPanel::show_run(const QString& name, const QString& under) {
    name_->setText(name);
    under_->setText(under);
    value_->clear();
    int first = 0;
    for (const auto& field : view_.fields()) {
        if (field.array.starts_with("von Mises")) first = value_->count();
        value_->addItem(field.label);
    }
    value_->setCurrentIndex(value_->count() > 0 ? first : -1);
    moved_->setEnabled(view_.can_deform());
    moved_->setCurrentIndex(1);
    show_parts();
    range_->setText(view_.range_text());
}

void ResultsPanel::show_parts() {
    part_->clear();
    const int row = value_->currentIndex();
    rows_->setRowVisible(part_, false);
    if (row < 0) return;
    for (const auto& part : view_.fields()[static_cast<std::size_t>(row)].parts) part_->addItem(part);
    rows_->setRowVisible(part_, part_->count() > 0);
}

void ResultsPanel::draw() {
    view_.draw_field(value_->currentIndex(), std::max(0, part_->currentIndex()));
    range_->setText(view_.range_text());
}

}  // namespace matrix::desktop
