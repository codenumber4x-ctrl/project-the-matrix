#pragma once

#include <QString>
#include <QWidget>

namespace matrix::desktop {

/// The scale bar and short texts over the 3D view. It lets every click through.
class ViewNotes : public QWidget {
  public:
    explicit ViewNotes(QWidget* view);

    void set_unit(const QString& unit, double metres);
    void set_scale(double metres_per_pixel);
    void set_text(const QString& text);        ///< top left, such as the moment shown
    void set_measure(const QString& text);     ///< the last measured distance
    [[nodiscard]] QString in_unit(double metres) const;
    [[nodiscard]] QString scale_text() const;  ///< such as 50 mm

  protected:
    void paintEvent(QPaintEvent* event) override;

  private:
    [[nodiscard]] double bar_metres() const;

    QString unit_ = "mm";
    double unit_metres_ = 1e-3;
    double metres_per_pixel_ = 0.0;
    QString text_;
    QString measure_;
};

}  // namespace matrix::desktop
