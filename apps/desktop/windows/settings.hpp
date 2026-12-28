#pragma once

#include <QDialog>

namespace matrix::desktop {

/// Appearance of the window. Every change shows at once.
class SettingsWindow : public QDialog {
    Q_OBJECT
  public:
    explicit SettingsWindow(QWidget* parent);

  signals:
    void theme_wanted(bool light, double text_scale);
    void unit_wanted(int number);
    void layout_wanted();
};

struct LengthUnit {
    const char* name;
    double metres;
};
/// What lengths and the scale bar can be shown in.
inline constexpr LengthUnit kLengthUnits[] = {{"mm", 1e-3}, {"cm", 1e-2}, {"m", 1.0}, {"in", 0.0254}};

}  // namespace matrix::desktop
