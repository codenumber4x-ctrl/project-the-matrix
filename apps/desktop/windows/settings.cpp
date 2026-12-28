#include "apps/desktop/windows/settings.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

#include "apps/desktop/layout.hpp"

namespace matrix::desktop {

SettingsWindow::SettingsWindow(QWidget* parent) : QDialog(parent) {
    setAttribute(Qt::WA_DeleteOnClose);
    setObjectName("settings");
    setWindowTitle(tr("Settings"));
    resize(scaled(620), scaled(420));
    auto* column = new QVBoxLayout(this);
    column->setContentsMargins(scaled(16), scaled(16), scaled(16), scaled(16));
    column->setSpacing(scaled(12));
    auto* search = new QLineEdit;
    search->setPlaceholderText(tr("Search all settings"));
    search->setAccessibleName(tr("Search all settings"));
    column->addWidget(search);
    auto* title = new QLabel(tr("Appearance"));
    title->setProperty("role", "title");
    column->addWidget(title);

    auto* body = new QWidget;
    body->setObjectName("body");
    auto* rows = new QFormLayout(body);
    rows->setContentsMargins(0, 0, 0, 0);
    rows->setVerticalSpacing(scaled(10));
    rows->setHorizontalSpacing(scaled(16));
    rows->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    const auto add = [&](const QString& name, const QString& tip, const QStringList& entries, int now) {
        auto* box = new QComboBox;
        box->addItems(entries);
        box->setCurrentIndex(now);
        box->setAccessibleName(name);
        box->setToolTip(tip);
        rows->addRow(name, box);
        return box;
    };
    auto* theme = add(tr("Theme"), tr("Neutral grey, so that colours of results look right."),
                      {tr("Dark"), tr("Light")}, is_light() ? 1 : 0);
    theme->setObjectName("theme");
    QStringList sizes;
    for (int size = 100; size <= 200; size += 25) sizes << QString("%1 %").arg(size);
    auto* size = add(tr("Text size"), tr("Fields and buttons grow with the text."), sizes,
                     static_cast<int>((text_scale() - 1.0) * 4 + 0.5));
    size->setObjectName("text_size");
    QStringList units;
    for (const auto& unit : kLengthUnits) units << unit.name;
    auto* unit = add(tr("Lengths in the 3D view"),
                     tr("Used by the scale bar and by Measure. Files keep their own unit."), units,
                     window_settings().value("length_unit", 0).toInt());
    auto* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setWidget(body);
    column->addWidget(scroll, 1);

    auto* buttons = new QHBoxLayout;
    auto* layout = new QPushButton(tr("Back to the first layout"));
    auto* close = new QPushButton(tr("Close"));
    buttons->addWidget(layout);
    buttons->addStretch(1);
    buttons->addWidget(close);
    column->addLayout(buttons);

    const auto show = [this, theme, size] {
        emit theme_wanted(theme->currentIndex() == 1, 1.0 + size->currentIndex() / 4.0);
    };
    connect(theme, &QComboBox::activated, this, show);
    connect(size, &QComboBox::activated, this, show);
    connect(unit, &QComboBox::activated, this, &SettingsWindow::unit_wanted);
    connect(layout, &QPushButton::clicked, this, &SettingsWindow::layout_wanted);
    connect(close, &QPushButton::clicked, this, &QDialog::accept);
    connect(search, &QLineEdit::textChanged, this, [rows](const QString& words) {
        for (int i = 0; i < rows->rowCount(); ++i) {
            const auto* name = qobject_cast<QLabel*>(rows->itemAt(i, QFormLayout::LabelRole)->widget());
            rows->setRowVisible(i, name->text().contains(words, Qt::CaseInsensitive));
        }
    });
}

}  // namespace matrix::desktop
