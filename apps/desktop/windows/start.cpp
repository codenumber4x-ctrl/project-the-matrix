#include "apps/desktop/windows/start.hpp"

#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QFrame>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QToolButton>
#include <QVBoxLayout>

#include "apps/desktop/icons.hpp"
#include "apps/desktop/layout.hpp"
#include "apps/desktop/text.hpp"

namespace matrix::desktop {

namespace {

QHBoxLayout* heading(const QString& text) {
    auto* row = new QHBoxLayout;
    auto* name = new QLabel(text);
    name->setProperty("role", "group");
    auto* line = new QFrame;
    line->setProperty("role", "line");
    row->addWidget(name);
    row->addWidget(line, 1);
    return row;
}

QString when(const QDateTime& time) {
    if (!time.isValid()) return {};
    const qint64 days = time.date().daysTo(QDate::currentDate());
    if (days == 0) return StartScreen::tr("Today, %1").arg(time.toString("HH:mm"));
    if (days == 1) return StartScreen::tr("Yesterday");
    return time.toString("d MMMM yyyy");
}

}  // namespace

StartScreen::StartScreen(QWidget* parent)
    : QWidget(parent), recent_(new QTableWidget(0, 3)), tools_(new QWidget) {
    setObjectName("start_screen");
    auto* column = new QVBoxLayout(this);
    column->setContentsMargins(scaled(28), scaled(22), scaled(28), scaled(22));
    column->setSpacing(scaled(12));
    auto* title = new QLabel(tr("The Matrix"));
    title->setProperty("role", "title");
    column->addWidget(title);
    auto* sides = new QHBoxLayout;
    sides->setSpacing(scaled(24));
    auto* left = new QVBoxLayout;
    left->setSpacing(scaled(8));
    left->addLayout(heading(tr("Start")));
    const std::vector<Action> starts = {
        {tr("New project"), "NewProject", tr("Makes a folder for a new project."), true},
        {tr("Open project..."), "@open", tr("Opens the folder of a project.")},
        {tr("Open an example"), "OpenExample", tr("Makes a copy of a finished example to try.")},
        {tr("Work on one file"), "MeshFile",
         tr("Meshes a file without a project. Other steps are in the File menu.")},
    };
    for (const auto& action : starts) {
        auto* button = new QPushButton(action.label);
        button->setProperty("main", action.main);
        button->setMinimumWidth(scaled(210));
        button->setEnabled(can_run(action));
        button->setToolTip(button->isEnabled() ? action.tip : tr("This comes in a later version."));
        connect(button, &QPushButton::clicked, this, [this, action] { emit wanted(action); });
        left->addWidget(button);
    }
    left->addStretch(1);
    sides->addLayout(left);
    auto* right = new QVBoxLayout;
    right->setSpacing(scaled(8));
    right->addLayout(heading(tr("Recent projects")));
    recent_->setObjectName("recent");
    recent_->setAccessibleName(tr("Recent projects"));
    recent_->setHorizontalHeaderLabels({tr("Name"), tr("Last opened"), tr("Folder")});
    recent_->verticalHeader()->hide();
    recent_->setShowGrid(false);
    recent_->setTabKeyNavigation(false);
    recent_->setSelectionBehavior(QAbstractItemView::SelectRows);
    recent_->setSelectionMode(QAbstractItemView::SingleSelection);
    recent_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    recent_->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    recent_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    recent_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    recent_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    recent_->horizontalHeader()->setMinimumSectionSize(scaled(130));
    connect(recent_, &QTableWidget::cellActivated, this,
            [this](int row) { emit project_wanted(recent_->item(row, 0)->data(Qt::UserRole).toString()); });
    right->addWidget(recent_, 1);
    sides->addLayout(right, 1);
    column->addLayout(sides, 1);
    column->addLayout(heading(tr("Tools on this computer")));
    auto* below = new QHBoxLayout;
    auto* row = new FlowLayout(tools_, scaled(18));
    row->addWidget(new QLabel(tr("Not looked at yet")));
    below->addWidget(tools_, 1);
    auto* manager = new QPushButton(tr("Tool manager"));
    connect(manager, &QPushButton::clicked, this, [this] { emit wanted({tr("Tool manager"), "@tools"}); });
    below->addWidget(manager, 0, Qt::AlignTop);
    column->addLayout(below);
    refresh();
}

void StartScreen::refresh() {
    const QStringList folders = recent_projects();
    recent_->setRowCount(static_cast<int>(folders.size()));
    for (int i = 0; i < recent_->rowCount(); ++i) {
        const QString& folder = folders[i];
        QString name = QFileInfo(folder).completeBaseName();
        auto* cell = new QTableWidgetItem(name);
        cell->setData(Qt::UserRole, folder);
        recent_->setItem(i, 0, cell);
        recent_->setItem(i, 1, new QTableWidgetItem(when(last_opened(folder))));
        QString shown = folder;
        if (shown.startsWith(QDir::homePath())) shown.replace(0, QDir::homePath().size(), "~");
        recent_->setItem(i, 2, new QTableWidgetItem(shown));
    }
    if (recent_->rowCount() > 0) recent_->selectRow(0);
}

void StartScreen::show_tools(const Json& tools) {
    auto* row = tools_->layout();
    while (auto* item = row->takeAt(0)) {
        delete item->widget();
        delete item;
    }
    for (const auto& tool : tools) {
        const std::string state = tool.value("state", "");
        const bool ready = state == "installed" || state == "own";
        const bool broken = state == "broken";
        auto* one = new QToolButton;
        one->setProperty("plain", true);
        one->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        one->setIcon(state_icon(ready ? "ok" : broken ? "failed" : "missing"));
        const QString version = tool.contains("version") && tool["version"].is_string()
                                    ? qs(tool["version"].get<std::string>()).left(12)
                                    : QString();
        const QString name = qs(tool.value("name", ""));
        one->setText(ready    ? (name + " " + version).trimmed()
                     : broken ? tr("%1 does not start").arg(name)
                              : tr("%1 not installed").arg(name));
        one->setToolTip(qs(tool.value("does", "")) + "\n" + qs(tool.value("fix", "")));
        connect(one, &QToolButton::clicked, this, [this] { emit wanted({tr("Tool manager"), "@tools"}); });
        row->addWidget(one);
    }
}

}  // namespace matrix::desktop
