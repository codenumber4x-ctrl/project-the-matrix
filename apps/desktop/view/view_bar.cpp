#include "apps/desktop/view/view_bar.hpp"

#include <QHBoxLayout>
#include <QStandardItemModel>

#include "apps/desktop/layout.hpp"

namespace matrix::desktop {

ViewBar::ViewBar(QWidget* parent) : QWidget(parent), corner_(new QWidget) {
    QLayout* row = new FlowLayout(this, scaled(8));
    const auto button = [&](const QString& text, const QString& action, const QString& tip) {
        auto* one = new QToolButton;
        one->setText(text);
        one->setToolTip(tip);
        one->setAccessibleName(text);
        connect(one, &QToolButton::clicked, this, [this, action] { emit wanted(action); });
        row->addWidget(one);
        return one;
    };
    const auto list = [&](const QString& name, const QString& tip,
                          const QList<std::pair<QString, QString>>& entries) {
        auto* one = new QComboBox;
        one->setAccessibleName(name);
        one->setToolTip(tip);
        for (const auto& [text, action] : entries) {
            one->addItem(text, action);
            // What does not work yet is shown, but cannot be chosen.
            if (!action.isEmpty()) continue;
            qobject_cast<QStandardItemModel*>(one->model())->item(one->count() - 1)->setEnabled(false);
        }
        connect(one, &QComboBox::activated, this,
                [this, one](int i) { emit wanted(one->itemData(i).toString()); });
        row->addWidget(one);
        return one;
    };
    list(tr("What a click selects"), tr("What a click selects. Edges and points come later."),
         {{tr("Pick: part"), "@pick:part"},
          {tr("Pick: face"), "@pick:face"},
          {tr("Pick: faces up to an edge"), "@pick:patch"},
          {tr("Pick: side"), "@pick:side"},
          {tr("Edge (later)"), ""},
          {tr("Point (later)"), ""}});
    list(tr("How to select"), tr("One item, or all inside a drawn box."),
         {{tr("Click"), "@area:click"}, {tr("Box"), "@area:box"}});
    button(tr("By rule"), "@find",
           tr("Selects by name, kind, state, or tag: type above the outline and press Enter."));
    static_cast<FlowLayout*>(row)->push_right();
    list(tr("How parts are drawn"), tr("How the parts are drawn. The model does not change."),
         {{tr("Solid"), "@style:solid"},
          {tr("See-through"), "@style:see_through"},
          {tr("Wireframe"), "@style:wireframe"},
          {tr("With mesh"), "@style:with_mesh"}});
    button(tr("Hide"), "@hide",
           tr("Hides the selected parts in this view only. They stay in every study. Key: H"));
    button(tr("Fit all"), "@fit_all", tr("Shows the whole model. Key: Home"));
    button(tr("Zoom to it"), "@fit", tr("Moves the view to the selection. Key: Z"));
    row = new QHBoxLayout(corner_);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(scaled(8));
    list(tr("Look from"), tr("Turns the view to one side of the body."),
         {{tr("Corner view"), "@look:corner"},
          {tr("Front view"), "@look:front"},
          {tr("Back view"), "@look:back"},
          {tr("Left view"), "@look:left"},
          {tr("Right view"), "@look:right"},
          {tr("Top view"), "@look:top"},
          {tr("Bottom view"), "@look:bottom"}});
    section_ =
        button(tr("Section"), "@section", tr("Cuts the model open with a plane that can be dragged. Key: S"));
    measure_ = button(tr("Measure"), "@measure", tr("Measures the distance between two points."));
    section_->setCheckable(true);
    measure_->setCheckable(true);
}

}  // namespace matrix::desktop
