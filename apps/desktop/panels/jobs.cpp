#include "apps/desktop/panels/jobs.hpp"

#include <QHeaderView>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QVBoxLayout>

#include "apps/desktop/icons.hpp"
#include "apps/desktop/layout.hpp"
#include "apps/desktop/text.hpp"

namespace matrix::desktop {

QString duration_text(double seconds) {
    const int whole = static_cast<int>(seconds);
    if (whole < 60) return JobsPanel::tr("%1 s").arg(seconds, 0, 'f', seconds < 10 ? 1 : 0);
    if (whole < 3600) return JobsPanel::tr("%1 min %2 s").arg(whole / 60).arg(whole % 60);
    return JobsPanel::tr("%1 h %2 min").arg(whole / 3600).arg(whole / 60 % 60);
}

JobsPanel::JobsPanel(SessionLink& link, QWidget* parent)
    : QWidget(parent), link_(link), table_(new QTableWidget(0, 6)) {
    auto* column = new QVBoxLayout(this);
    column->setContentsMargins(scaled(8), scaled(8), scaled(8), scaled(8));
    auto* none = new QLabel(tr("Nothing is running. Long actions, such as meshing and solving, appear here."));
    none->setProperty("role", "hint");
    none->setAlignment(Qt::AlignTop);
    none_ = none;
    table_->setObjectName("jobs");
    table_->setAccessibleName(tr("Jobs"));
    table_->setHorizontalHeaderLabels({tr("Job"), tr("State"), tr("Progress"), tr("Now"), tr("Time"), ""});
    table_->verticalHeader()->hide();
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setShowGrid(false);
    table_->setTabKeyNavigation(false);
    auto* head = table_->horizontalHeader();
    head->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    for (const int i : {0, 1, 4, 5}) head->setSectionResizeMode(i, QHeaderView::ResizeToContents);
    head->setSectionResizeMode(2, QHeaderView::Fixed);
    head->resizeSection(2, scaled(170));
    head->setSectionResizeMode(3, QHeaderView::Stretch);
    column->addWidget(none_);
    column->addWidget(table_, 1);
    connect(&link_, &SessionLink::jobs_changed, this, &JobsPanel::refresh);
    refresh();
}

void JobsPanel::refresh() {
    const auto& jobs = link_.jobs();
    const int count = static_cast<int>(jobs.size());
    none_->setVisible(count == 0);
    table_->setVisible(count > 0);
    // Rows are kept, because a new Cancel button under the pointer would lose the click.
    while (table_->rowCount() < count) {
        const int row = 0;
        const auto& job = jobs[static_cast<std::size_t>(table_->rowCount())];
        table_->insertRow(row);
        for (const int i : {0, 1, 3, 4}) table_->setItem(row, i, new QTableWidgetItem);
        table_->item(row, 0)->setText(job->label);
        auto* bar = new QProgressBar;
        bar->setAccessibleName(job->label);
        table_->setCellWidget(row, 2, bar);
        auto* stop = new QPushButton(tr("Cancel"));
        stop->setAccessibleName(tr("Cancel %1").arg(job->label));
        connect(stop, &QPushButton::clicked, this, [this, number = job->number] { link_.stop(number); });
        table_->setCellWidget(row, 5, stop);
        table_->setRowHeight(row, stop->sizeHint().height() + 4);
    }
    for (int i = 0; i < count; ++i) {
        const auto& job = jobs[static_cast<std::size_t>(count - 1 - i)];  // the newest is on top
        const bool runs = job->state == Job::State::kRunning;
        const std::string state = runs                                    ? "running"
                                  : job->state == Job::State::kFinished   ? "ok"
                                  : job->state == Job::State::kStopped    ? "missing"
                                                                          : "failed";
        table_->item(i, 1)->setIcon(state_icon(state));
        table_->item(i, 1)->setText(job->state == Job::State::kStopped    ? tr("Cancelled")
                                    : job->state == Job::State::kFinished ? tr("Finished")
                                                                          : look_of(state).word);
        auto* bar = qobject_cast<QProgressBar*>(table_->cellWidget(i, 2));
        bar->setRange(0, runs && job->share < 0 ? 0 : 100);
        bar->setValue(static_cast<int>(std::max(0.0, job->share) * 100));
        table_->item(i, 3)->setText(job->state == Job::State::kFailed ? qs(job->problem.text) : job->text);
        table_->item(i, 4)->setText(duration_text(job->seconds));
        table_->cellWidget(i, 5)->setVisible(runs);
    }
}

}  // namespace matrix::desktop
