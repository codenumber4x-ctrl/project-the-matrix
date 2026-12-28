#pragma once

#include <QColor>
#include <QString>
#include <QWidget>
#include <optional>
#include <vector>

#include "core/commands/command.hpp"

namespace matrix::desktop {

struct Curve {
    QString name;
    QString unit;
    std::vector<double> x, y;
};

/// Curves over one common axis. All of them share one unit, so that they can be compared.
struct PlotData {
    QString title;
    QString x_name;
    QString x_unit;
    std::vector<Curve> curves;
};

/// Finds curves in the answer of a command: {"x": {"name", "unit", "values"}, "curves": [{"name", "unit",
/// "values"}]}, or lists of numbers with the same length, of which the first is the axis.
std::optional<PlotData> read_curves(const Json& answer, const QString& title);

/// Draws curves with units. The pointer reads off values.
class PlotView : public QWidget {
    Q_OBJECT
  public:
    explicit PlotView(QWidget* parent = nullptr);

    void plot(PlotData data);
    [[nodiscard]] const PlotData& data() const { return data_; }
    /// Saves the curves as CSV, with units in the heads.
    bool export_table(const QString& file) const;
    [[nodiscard]] QSize sizeHint() const override { return {600, 240}; }

  protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

  private:
    [[nodiscard]] QRectF area() const;
    void draw_pointer(QPainter& paint) const;

    PlotData data_;
    double low_x_ = 0, high_x_ = 1, low_y_ = 0, high_y_ = 1;
    std::optional<double> pointer_;  ///< on the common axis
};

/// Round numbers between low and high, about `count` of them.
std::vector<double> round_steps(double low, double high, int count);

}  // namespace matrix::desktop
