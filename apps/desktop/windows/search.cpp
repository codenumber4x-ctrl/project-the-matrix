#include "apps/desktop/windows/search.hpp"

#include <QKeyEvent>
#include <QVBoxLayout>
#include <set>

#include "apps/desktop/icons.hpp"
#include "apps/desktop/layout.hpp"
#include "apps/desktop/text.hpp"

namespace matrix::desktop {

namespace {
constexpr int kAction = Qt::UserRole;
constexpr int kItem = Qt::UserRole + 1;
constexpr int kMost = 60;
}  // namespace

SearchWindow::SearchWindow(SessionLink& link, std::vector<Action> window_actions, QWidget* parent)
    : QDialog(parent, Qt::Popup),
      link_(link),
      actions_(std::move(window_actions)),
      words_(new QLineEdit),
      list_(new QListWidget) {
    setAttribute(Qt::WA_DeleteOnClose);
    setAccessibleName(tr("Search commands and parts"));
    auto* column = new QVBoxLayout(this);
    column->setContentsMargins(scaled(8), scaled(8), scaled(8), scaled(8));
    words_->setPlaceholderText(tr("Search commands and parts"));
    words_->setAccessibleName(tr("Search"));
    list_->setAccessibleName(tr("Found"));
    column->addWidget(words_);
    column->addWidget(list_, 1);
    std::set<QString> known;
    for (const auto& action : actions_) known.insert(action.command);
    for (const auto& info : list_commands()) {
        if (known.contains(qs(info.name))) continue;
        actions_.push_back({qs(info.label), qs(info.name), qs(info.help)});
    }
    words_->installEventFilter(this);
    connect(words_, &QLineEdit::textChanged, this, &SearchWindow::refresh);
    connect(words_, &QLineEdit::returnPressed, this, &SearchWindow::choose);
    connect(list_, &QListWidget::itemClicked, this, &SearchWindow::choose);
    refresh();
    words_->setFocus();
}

bool SearchWindow::eventFilter(QObject* object, QEvent* event) {
    // The arrow keys move in the list while the user keeps typing.
    if (event->type() == QEvent::KeyPress) {
        const int key = static_cast<QKeyEvent*>(event)->key();
        const int step = key == Qt::Key_Down ? 1 : key == Qt::Key_Up ? -1 : 0;
        if (step != 0 && list_->count() > 0) {
            list_->setCurrentRow((list_->currentRow() + step + list_->count()) % list_->count());
            return true;
        }
    }
    return QDialog::eventFilter(object, event);
}

void SearchWindow::refresh() {
    list_->clear();
    const QStringList words = words_->text().split(' ', Qt::SkipEmptyParts);
    const auto fits = [&](const QString& text) {
        return std::all_of(words.begin(), words.end(),
                           [&](const QString& word) { return text.contains(word, Qt::CaseInsensitive); });
    };
    const auto add = [&](const QString& text, bool usable) {
        auto* row = new QListWidgetItem(text, list_);
        if (!usable) row->setFlags(Qt::NoItemFlags);
        return row;
    };
    // Names that fit come before texts that fit.
    for (const bool in_name : {true, false}) {
        for (std::size_t i = 0; i < actions_.size() && list_->count() < kMost; ++i) {
            const auto& action = actions_[i];
            const QString name = QString(action.label).remove('&').remove("...");
            const bool named = fits(name);
            if (named != in_name || (!named && !fits(name + " " + action.tip + " " + action.command)))
                continue;
            const bool usable = can_run(action);
            add(name + (usable ? (action.tip.isEmpty() ? QString() : "    " + action.tip) : tr("    later")),
                usable)
                ->setData(kAction, static_cast<int>(i));
        }
    }
    if (!words.isEmpty()) {
        for (const auto& item : link_.session().items()) {
            if (list_->count() >= kMost) break;
            if (!fits(qs(item.name))) continue;
            auto* row = add(qs(item.name) + "    " + plain(item.kind), true);
            row->setIcon(state_icon(item.state));
            row->setData(kItem, qs(item.id));
        }
    }
    for (int i = 0; i < list_->count(); ++i) {
        if (!(list_->item(i)->flags() & Qt::ItemIsEnabled)) continue;
        list_->setCurrentRow(i);
        break;
    }
}

void SearchWindow::choose() {
    const auto* row = list_->currentItem();
    if (!row || !(row->flags() & Qt::ItemIsEnabled)) return;
    const QString id = row->data(kItem).toString();
    const int number = row->data(kAction).toInt();
    if (id.isEmpty()) {
        const Action action = actions_[static_cast<std::size_t>(number)];
        close();
        emit wanted(action);
    } else {
        close();
        emit item_wanted(id);
    }
}

}  // namespace matrix::desktop
