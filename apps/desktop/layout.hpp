#pragma once

#include <QColor>
#include <QDateTime>
#include <QLayout>
#include <QSettings>
#include <QStringList>
#include <QWidget>

namespace matrix::desktop {

/// Colours of the theme in use.
struct Colours {
    QColor base, panel, field, line, text, hint, accent, chosen, good, warn, bad;
    QColor sky, ground;  ///< behind the 3D view, from top to bottom
};
const Colours& colours();

/// Changes colour and size at once. `text_scale` goes from 1 to 2.
void set_theme(bool light, double text_scale);
[[nodiscard]] bool is_light();
[[nodiscard]] double text_scale();
/// A length in the window that grows with the text.
[[nodiscard]] int scaled(int pixels);

/// Settings of this window for this user: theme, sizes, and places of panels.
QSettings& window_settings();

/// Theme and text size of the user's settings, which the command line and Python can change too.
bool light_wanted();
double text_scale_wanted();
void keep_theme(bool light, double text_scale);

/// The newest first. Every way to open a project adds to this list, not only the window.
[[nodiscard]] QStringList recent_projects();
/// When this window opened it last. Not valid if it never did.
[[nodiscard]] QDateTime last_opened(const QString& folder);
void remember_opening(const QString& folder);

/// Puts widgets beside each other, and starts a new row when there is no room.
class FlowLayout : public QLayout {
  public:
    explicit FlowLayout(QWidget* parent = nullptr, int gap = 8);
    ~FlowLayout() override;

    /// Everything after this stands at the right side, as long as there is room.
    void push_right() { right_from_ = count(); }

    void addItem(QLayoutItem* item) override { items_.append(item); }
    [[nodiscard]] int count() const override { return static_cast<int>(items_.size()); }
    [[nodiscard]] QLayoutItem* itemAt(int index) const override { return items_.value(index); }
    QLayoutItem* takeAt(int index) override;
    [[nodiscard]] Qt::Orientations expandingDirections() const override { return {}; }
    [[nodiscard]] bool hasHeightForWidth() const override { return true; }
    [[nodiscard]] int heightForWidth(int width) const override { return place({0, 0, width, 0}, false); }
    [[nodiscard]] QSize sizeHint() const override { return minimumSize(); }
    [[nodiscard]] QSize minimumSize() const override;
    void setGeometry(const QRect& area) override;

  private:
    [[nodiscard]] int place(const QRect& area, bool move) const;

    QList<QLayoutItem*> items_;
    int gap_;
    int right_from_ = -1;
};

}  // namespace matrix::desktop
