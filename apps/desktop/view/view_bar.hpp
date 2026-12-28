#pragma once

#include <QComboBox>
#include <QToolButton>
#include <QWidget>

namespace matrix::desktop {

/// What a click selects, how parts are drawn, and from where they are seen. Every button does an action of the
/// window, so the bar only names it.
class ViewBar : public QWidget {
    Q_OBJECT
  public:
    explicit ViewBar(QWidget* parent = nullptr);

    /// The view tools that stand beside the buttons of the page.
    [[nodiscard]] QWidget* corner() const { return corner_; }
    [[nodiscard]] QToolButton* section() const { return section_; }
    [[nodiscard]] QToolButton* measure() const { return measure_; }

  signals:
    void wanted(const QString& action);  ///< a name such as @fit_all

  private:
    QWidget* corner_;
    QToolButton* section_ = nullptr;
    QToolButton* measure_ = nullptr;
};

}  // namespace matrix::desktop
