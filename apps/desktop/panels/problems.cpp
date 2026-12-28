#include "apps/desktop/panels/problems.hpp"

#include <QHeaderView>
#include <QLabel>
#include <QVBoxLayout>
#include <algorithm>

#include "apps/desktop/icons.hpp"
#include "apps/desktop/layout.hpp"
#include "apps/desktop/text.hpp"

namespace matrix::desktop {

ProblemsPanel::ProblemsPanel(SessionLink& link, Selection& selection, QWidget* parent)
    : QWidget(parent), link_(link), selection_(selection), table_(new QTableWidget(0, 4)) {
    auto* column = new QVBoxLayout(this);
    column->setContentsMargins(scaled(8), scaled(8), scaled(8), scaled(8));
    auto* none = new QLabel("✓ " + tr("No problems."));
    none->setProperty("role", "hint");
    none->setAlignment(Qt::AlignTop);
    none_ = none;
    table_->setObjectName("problems");
    table_->setAccessibleName(tr("Problems"));
    table_->setHorizontalHeaderLabels({tr("Level"), tr("Problem"), tr("Where"), tr("What to do")});
    table_->verticalHeader()->hide();
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setShowGrid(false);
    table_->setTabKeyNavigation(false);
    table_->setWordWrap(true);
    table_->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    table_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    table_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    table_->verticalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    column->addWidget(none_);
    column->addWidget(table_, 1);

    const auto choose = [this](int row) {
        if (row < 0 || row >= count()) return;
        const QString id = rows_[static_cast<std::size_t>(row)].item;
        if (!id.isEmpty()) selection_.set({id});
    };
    connect(table_, &QTableWidget::cellClicked, this, choose);
    connect(table_, &QTableWidget::cellActivated, this, choose);
    connect(&link_, &SessionLink::changed, this, &ProblemsPanel::show_problems);
    // What an action said stays until another action works.
    connect(&link_, &SessionLink::acted, this, [this] {
        notes_.clear();
        show_problems();
    });
    connect(&link_, &SessionLink::failed, this,
            [this](const QString& label, const Problem& problem) { note(label, problem, "failed"); });
    connect(&link_, &SessionLink::warned, this,
            [this](const QString& label, const Problem& problem) { note(label, problem, "warning"); });
    show_problems();
}

void ProblemsPanel::note(const QString& label, const Problem& problem, const std::string& state) {
    std::erase_if(notes_, [&](const Row& row) { return row.problem.text == problem.text; });
    notes_.insert(notes_.begin(), {state, problem, label, {}});
    show_problems();
}

void ProblemsPanel::show_problems() {
    rows_ = notes_;
    const auto items = link_.session().items();
    for (const auto& item : items) {
        if (item.suppressed || item.note.empty()) continue;
        if (item.state == "warning" || item.state == "missing" || item.state == "failed" ||
            item.state == "out_of_date") {
            rows_.push_back({item.state, {"", item.note, ""}, qs(item.name), qs(item.id)});
        }
    }
    for (const auto& problem : link_.session().problems()) {
        // The project names the item in its text. Its own line then gets the advice as well.
        const auto same = std::find_if(rows_.begin(), rows_.end(), [&](const Row& row) {
            return !row.item.isEmpty() && problem.text.starts_with(row.place.toStdString()) &&
                   problem.text.find(row.problem.text) != std::string::npos;
        });
        if (same != rows_.end()) {
            same->problem.code = problem.code;
            same->problem.fix = problem.fix;
            continue;
        }
        const auto about = std::find_if(items.begin(), items.end(), [&](const Item& item) {
            return problem.text.find(item.name) != std::string::npos ||
                   problem.text.find(item.id) != std::string::npos;
        });
        const bool found = about != items.end();
        rows_.push_back({problem.code == "E-MISSING" ? "missing" : "warning", problem,
                         found ? qs(about->name) : tr("Project"), found ? qs(about->id) : QString()});
    }
    table_->setRowCount(count());
    for (int i = 0; i < count(); ++i) {
        const Row& row = rows_[static_cast<std::size_t>(i)];
        auto* level = new QTableWidgetItem(state_icon(row.state), look_of(row.state).word);
        level->setToolTip(qs(row.problem.code));
        table_->setItem(i, 0, level);
        table_->setItem(i, 1, new QTableWidgetItem(qs(row.problem.text)));
        table_->setItem(i, 2, new QTableWidgetItem(row.place));
        const QString fix = qs(row.problem.fix);
        table_->setItem(
            i, 3,
            new QTableWidgetItem(fix.isEmpty() && !row.item.isEmpty() ? tr("Select it to see more") : fix));
    }
    table_->setVisible(!rows_.empty());
    none_->setVisible(rows_.empty());
    emit counted(count());
}

}  // namespace matrix::desktop
