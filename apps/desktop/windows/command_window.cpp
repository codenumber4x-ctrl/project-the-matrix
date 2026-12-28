#include "apps/desktop/windows/command_window.hpp"

#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

#include "apps/desktop/layout.hpp"
#include "apps/desktop/text.hpp"

namespace matrix::desktop {

CommandWindow::CommandWindow(const CommandInfo& info, SessionLink& link, Selection& selection,
                             const Json& preset, QWidget* parent)
    : QDialog(parent), info_(info), link_(link) {
    setAttribute(Qt::WA_DeleteOnClose);
    setWindowTitle(qs(info.label));
    auto* column = new QVBoxLayout(this);
    column->setContentsMargins(scaled(16), scaled(14), scaled(16), scaled(14));
    column->setSpacing(scaled(10));
    auto* title = new QLabel(qs(info.label));
    title->setProperty("role", "title");
    column->addWidget(title);
    auto* help = new QLabel(qs(info.help));
    help->setProperty("role", "hint");
    help->setWordWrap(true);
    column->addWidget(help);

    form_ = new Form(info, link.session(), selection.ids(), preset);
    auto* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setWidget(form_);
    column->addWidget(scroll, 1);
    if (form_->asks_for_items()) {
        connect(&selection, &Selection::changed, this,
                [this, &selection] { form_->take_selection(selection.ids()); });
    }

    mistake_ = new QLabel;
    mistake_->setObjectName("mistake");
    mistake_->setProperty("role", "bad");
    mistake_->setWordWrap(true);
    mistake_->hide();
    column->addWidget(mistake_);
    auto* same = new QLabel(tr("Command line: %1\nPython: %2").arg(qs(info.command_line), qs(info.python)));
    same->setProperty("role", "hint");
    same->setWordWrap(true);
    same->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    column->addWidget(same);

    auto* buttons = new QHBoxLayout;
    buttons->addStretch(1);
    auto* cancel = new QPushButton(tr("Cancel"));
    auto* start = new QPushButton(qs(info.label));
    start->setObjectName("start");
    start->setProperty("main", true);
    start->setDefault(true);
    buttons->addWidget(cancel);
    buttons->addWidget(start);
    column->addLayout(buttons);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(start, &QPushButton::clicked, this, &CommandWindow::start);

    const int wanted = form_->sizeHint().height() + scaled(260);
    resize(scaled(520), std::min(wanted, scaled(640)));
}

void CommandWindow::show_mistake(const QString& text) {
    mistake_->setText(text);
    mistake_->setVisible(!text.isEmpty());
}

void CommandWindow::start() {
    show_mistake(form_->check());
    if (!mistake_->isHidden()) return;
    const Command command{info_.name, form_->values()};
    if (info_.is_long) {
        link_.run(command);
        accept();
        return;
    }
    link_.run(command, [this](const Outcome<Result>& outcome) {
        if (outcome) {
            accept();
        } else {
            show_mistake(qs(outcome.problem().text) + ". " + qs(outcome.problem().fix));
        }
    });
}

}  // namespace matrix::desktop
