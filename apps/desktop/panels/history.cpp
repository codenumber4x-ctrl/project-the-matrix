#include "apps/desktop/panels/history.hpp"

#include <QClipboard>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <algorithm>

#include "apps/desktop/layout.hpp"
#include "apps/desktop/text.hpp"

namespace matrix::desktop {

HistoryPanel::HistoryPanel(SessionLink& link, QWidget* parent)
    : QWidget(parent), link_(link), table_(new QTableWidget(0, 5)) {
    auto* column = new QVBoxLayout(this);
    column->setContentsMargins(scaled(8), scaled(8), scaled(8), scaled(8));
    auto* row = new QHBoxLayout;
    auto* help = new QLabel(tr("Double-click a line to go back to that moment. Nothing is lost: you can come forward again."));
    help->setProperty("role", "hint");
    help->setWordWrap(true);
    auto* back = new QPushButton(tr("Go to this moment"));
    auto* copy = new QPushButton(tr("Copy as Python"));
    row->addWidget(help, 1);
    row->addWidget(back);
    row->addWidget(copy);
    column->addLayout(row);
    table_->setObjectName("history");
    table_->setAccessibleName(tr("History"));
    table_->setHorizontalHeaderLabels({tr("No."), tr("Time"), tr("Action"), tr("From"), tr("Python")});
    table_->verticalHeader()->hide();
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setShowGrid(false);
    table_->setTabKeyNavigation(false);
    table_->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    table_->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Stretch);
    column->addWidget(table_, 1);
    connect(table_, &QTableWidget::cellActivated, this, &HistoryPanel::go_to);
    connect(back, &QPushButton::clicked, this, [this] { go_to(table_->currentRow()); });
    connect(copy, &QPushButton::clicked, this, [this] {
        QStringList text;
        for (int i = table_->rowCount() - 1; i >= 0; --i) {
            const bool all = table_->selectionModel()->selectedRows().isEmpty();
            if (all || table_->selectionModel()->isRowSelected(i)) text << table_->item(i, 4)->text();
        }
        QGuiApplication::clipboard()->setText(text.join('\n'));
    });
    connect(&link_, &SessionLink::changed, this, &HistoryPanel::refresh);
    refresh();
}

void HistoryPanel::refresh() {
    lines_ = link_.session().history();
    std::reverse(lines_.begin(), lines_.end());
    table_->setRowCount(static_cast<int>(lines_.size()));
    for (int i = 0; i < table_->rowCount(); ++i) {
        const auto& line = lines_[static_cast<std::size_t>(i)];
        const auto* info = find_command(line.command.name);
        const auto time = QDateTime::fromString(qs(line.time), Qt::ISODate).toLocalTime();
        const QStringList cells{QString::number(line.number), time.isValid() ? time.toString("HH:mm:ss") : qs(line.time),
                                info ? qs(info->label) : qs(line.command.name), qs(line.source),
                                show_as_python(line.command)};
        for (int c = 0; c < cells.size(); ++c) {
            auto* cell = new QTableWidgetItem(cells[c]);
            cell->setForeground(line.undone ? colours().hint : colours().text);
            QFont font = cell->font();
            font.setStrikeOut(line.undone);
            cell->setFont(font);
            if (line.undone) cell->setToolTip(tr("Undone"));
            table_->setItem(i, c, cell);
        }
    }
}

void HistoryPanel::go_to(int row) {
    refresh();  // an action may have ended just now
    if (row < 0 || row >= static_cast<int>(lines_.size())) return;
    // Lines above are newer. Those that still count are undone, or this one and older ones are redone.
    int undo = 0;
    int redo = 0;
    for (int i = 0; i < static_cast<int>(lines_.size()); ++i) {
        const bool undone = lines_[static_cast<std::size_t>(i)].undone;
        if (i < row && !undone) ++undo;
        if (i >= row && undone) ++redo;
    }
    if (undo > 0) link_.undo(undo);
    if (undo == 0 && redo > 0) link_.redo(redo);
}

}  // namespace matrix::desktop
