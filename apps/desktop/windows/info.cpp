#include "apps/desktop/windows/info.hpp"

#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QTextBrowser>
#include <QTreeWidget>
#include <QVBoxLayout>

#include "apps/desktop/layout.hpp"
#include "apps/desktop/text.hpp"
#include "core/commands/session.hpp"

namespace matrix::desktop {

namespace {

QVBoxLayout* new_window(QWidget* parent, const QString& title, const QString& help, QSize size) {
    auto* window = new QDialog(parent);
    window->setAttribute(Qt::WA_DeleteOnClose);
    window->setWindowTitle(title);
    window->resize(size * text_scale());
    auto* column = new QVBoxLayout(window);
    column->setContentsMargins(scaled(16), scaled(14), scaled(16), scaled(14));
    column->setSpacing(scaled(10));
    auto* name = new QLabel(title);
    name->setProperty("role", "title");
    column->addWidget(name);
    if (!help.isEmpty()) {
        auto* text = new QLabel(help);
        text->setProperty("role", "hint");
        text->setWordWrap(true);
        column->addWidget(text);
    }
    return column;
}

QDialog* finish(QVBoxLayout* column) {
    auto* window = qobject_cast<QDialog*>(column->parentWidget());
    auto* row = new QHBoxLayout;
    row->addStretch(1);
    auto* close = new QPushButton(QDialog::tr("Close"));
    close->setDefault(true);
    QObject::connect(close, &QPushButton::clicked, window, &QDialog::accept);
    row->addWidget(close);
    column->addLayout(row);
    window->show();
    return window;
}

void fill(QTreeWidgetItem* above, const Json& value) {
    for (const auto& [key, one] : value.items()) {
        const QString name = value.is_array() ? QString::number(std::stoi(key) + 1) : plain(key);
        auto* row = new QTreeWidgetItem(above, {name});
        if (one.is_primitive()) {
            row->setText(1, one.is_string() ? qs(one.get<std::string>()) : qs(one.dump()));
        } else if (one.is_array() && one.size() > 200) {
            row->setText(1, QDialog::tr("%1 values").arg(one.size()));
        } else {
            fill(row, one);
        }
    }
}

}  // namespace

QDialog* show_table(QWidget* parent, const QString& title, const QString& help, const QStringList& heads,
                    const QList<QStringList>& rows) {
    auto* column = new_window(parent, title, help, {900, 560});
    auto* search = new QLineEdit;
    search->setPlaceholderText(QDialog::tr("Search"));
    search->setAccessibleName(QDialog::tr("Search"));
    column->addWidget(search);
    auto* table = new QTableWidget(static_cast<int>(rows.size()), static_cast<int>(heads.size()));
    table->setAccessibleName(title);
    table->setHorizontalHeaderLabels(heads);
    table->verticalHeader()->hide();
    table->setShowGrid(false);
    table->setTabKeyNavigation(false);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    for (int r = 0; r < rows.size(); ++r) {
        for (int c = 0; c < rows[r].size(); ++c) {
            auto* cell = new QTableWidgetItem(rows[r][c]);
            cell->setToolTip(rows[r][c]);
            table->setItem(r, c, cell);
        }
    }
    table->resizeColumnsToContents();
    for (int c = 0; c < table->columnCount(); ++c) table->setColumnWidth(c, std::min(table->columnWidth(c), scaled(300)));
    table->horizontalHeader()->setStretchLastSection(true);
    column->addWidget(table, 1);
    QObject::connect(search, &QLineEdit::textChanged, table, [table](const QString& words) {
        for (int r = 0; r < table->rowCount(); ++r) {
            bool good = false;
            for (int c = 0; c < table->columnCount(); ++c) {
                good = good || (table->item(r, c) && table->item(r, c)->text().contains(words, Qt::CaseInsensitive));
            }
            table->setRowHidden(r, !good);
        }
    });
    return finish(column);
}

QDialog* show_text(QWidget* parent, const QString& title, const QString& text, bool code) {
    auto* column = new_window(parent, title, {}, code ? QSize(860, 640) : QSize(620, 460));
    if (code) {
        auto* view = new QPlainTextEdit(text);
        view->setProperty("role", "code");
        view->setReadOnly(true);
        view->setAccessibleName(title);
        column->addWidget(view, 1);
    } else {
        auto* view = new QTextBrowser;
        view->setHtml(text);
        view->setOpenExternalLinks(true);
        view->setAccessibleName(title);
        column->addWidget(view, 1);
    }
    return finish(column);
}

QDialog* show_answer(QWidget* parent, const QString& title, const Json& value) {
    auto* column = new_window(parent, title, {}, {560, 460});
    auto* tree = new QTreeWidget;
    tree->setAccessibleName(title);
    tree->setHeaderLabels({QDialog::tr("Name"), QDialog::tr("Value")});
    tree->setAlternatingRowColors(true);
    if (value.is_structured()) fill(tree->invisibleRootItem(), value);
    tree->expandToDepth(1);
    tree->resizeColumnToContents(0);
    column->addWidget(tree, 1);
    return finish(column);
}

QDialog* show_reference(QWidget* parent) {
    QList<QStringList> rows;
    for (const auto& info : list_commands()) {
        rows.append({qs(info.label), qs(info.command_line), qs(info.python), qs(info.help), qs(info.group)});
    }
    return show_table(parent, QDialog::tr("Reference"),
                      QDialog::tr("Every action has the same name and does the same in the window, on the command line, and "
                                  "in Python."),
                      {QDialog::tr("Action"), QDialog::tr("Command line"), QDialog::tr("Python"), QDialog::tr("What it does"),
                       QDialog::tr("Group")},
                      rows);
}

}  // namespace matrix::desktop
