#include "apps/desktop/panels/plot.hpp"

#include <QFile>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QTextStream>
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

#include "apps/desktop/layout.hpp"
#include "apps/desktop/text.hpp"

namespace matrix::desktop {

namespace {

constexpr std::size_t kMostCurves = 8;  // more cannot be told apart by colour

// Checked for colour-blind users on the background of each theme.
const std::array<QColor, kMostCurves> kDark{"#338ced", "#e76624", "#00a888", "#d28e05",
                                            "#e24d8b", "#0aac23", "#9887ef", "#eb6263"};
const std::array<QColor, kMostCurves> kLight{"#257de0", "#f47230", "#00b894", "#f2a600",
                                             "#ee7fac", "#008a17", "#6a4ce2", "#ec4647"};

QColor curve_colour(std::size_t i) { return (is_light() ? kLight : kDark)[i]; }

bool is_numbers(const Json& value) {
    return value.is_array() && value.size() > 1 &&
           std::all_of(value.begin(), value.end(),
                       [](const Json& one) { return one.is_number() || one.is_null(); });
}

/// Without the places that have no value, such as those of a line outside the part.
void add_points(Curve& curve, const Json& x, const Json& y) {
    for (std::size_t i = 0; i < x.size(); ++i) {
        if (x[i].is_null() || y[i].is_null()) continue;
        curve.x.push_back(x[i].get<double>());
        curve.y.push_back(y[i].get<double>());
    }
}

QString with_unit(const QString& name, const QString& unit) {
    return unit.isEmpty() ? name : name + " (" + unit + ")";
}

/// "force_N" and "force (N)" both give the name and the unit.
Curve named(const std::string& key) {
    Curve curve;
    const auto open = key.rfind(" (");
    const auto line = key.rfind('_');
    if (open != std::string::npos && key.ends_with(')')) {
        curve.name = plain(key.substr(0, open));
        curve.unit = qs(key.substr(open + 2, key.size() - open - 3));
    } else if (line != std::string::npos && key.size() - line <= 4) {
        curve.name = plain(key.substr(0, line));
        curve.unit = qs(key.substr(line + 1));
    } else {
        curve.name = plain(key);
    }
    return curve;
}

}  // namespace

std::optional<PlotData> read_curves(const Json& answer, const QString& title) {
    PlotData data;
    data.title = title;
    if (!answer.is_object()) return std::nullopt;
    if (answer.contains("x") && answer["x"].is_object() && answer.contains("y") && answer["y"].is_array()) {
        const auto& axis = answer["x"];
        if (!axis.contains("values") || !is_numbers(axis["values"])) return std::nullopt;
        const Json& x = axis["values"];
        data.x_name = plain(axis.value("name", "x"));
        data.x_unit = qs(axis.value("unit", ""));
        for (const auto& one : answer["y"]) {
            if (!one.contains("values") || !is_numbers(one["values"]) || one["values"].size() != x.size())
                continue;
            Curve curve;
            curve.name = plain(one.value("name", ""));
            curve.unit = qs(one.value("unit", ""));
            add_points(curve, x, one["values"]);
            data.curves.push_back(std::move(curve));
        }
    } else {
        Json x;
        for (const auto& [key, value] : answer.items()) {
            if (!is_numbers(value)) continue;
            Curve curve = named(key);
            if (x.empty()) {
                x = value;
                data.x_name = curve.name;
                data.x_unit = curve.unit;
            } else if (value.size() == x.size()) {
                add_points(curve, x, value);
                data.curves.push_back(std::move(curve));
            }
        }
    }
    return data.curves.empty() ? std::nullopt : std::optional(data);
}

std::vector<double> round_steps(double low, double high, int count) {
    const double rough = (high - low) / std::max(1, count);
    if (!(rough > 0)) return {low};
    const double power = std::pow(10.0, std::floor(std::log10(rough)));
    const double first = rough / power;
    const double step = (first > 5 ? 10 : first > 2 ? 5 : first > 1 ? 2 : 1) * power;
    std::vector<double> steps;
    for (double at = std::ceil(low / step - 1e-9) * step; at <= high + step * 1e-9; at += step) {
        steps.push_back(std::abs(at) < step * 1e-9 ? 0.0 : at);
    }
    return steps;
}

PlotView::PlotView(QWidget* parent) : QWidget(parent) {
    setMouseTracking(true);
    setMinimumHeight(scaled(120));
}

void PlotView::plot(PlotData data) {
    // One axis has one unit. Curves in another unit stay out, and the panel says so in its list.
    if (!data.curves.empty()) {
        const QString unit = data.curves.front().unit;
        std::erase_if(data.curves, [&](const Curve& curve) { return curve.unit != unit; });
        if (data.curves.size() > kMostCurves) data.curves.resize(kMostCurves);
    }
    data_ = std::move(data);
    low_x_ = low_y_ = std::numeric_limits<double>::max();
    high_x_ = high_y_ = std::numeric_limits<double>::lowest();
    QStringList names;
    for (const auto& curve : data_.curves) {
        names << curve.name;
        for (const double x : curve.x) low_x_ = std::min(low_x_, x), high_x_ = std::max(high_x_, x);
        for (const double y : curve.y) low_y_ = std::min(low_y_, y), high_y_ = std::max(high_y_, y);
    }
    if (!(high_x_ > low_x_)) high_x_ = low_x_ + 1;
    if (!(high_y_ > low_y_)) high_y_ = low_y_ + 1;
    const double room = (high_y_ - low_y_) * 0.06;
    low_y_ -= room;
    high_y_ += room;
    setAccessibleName(data_.title);
    setAccessibleDescription(tr("%1 over %2").arg(names.join(", "), data_.x_name));
    update();
}

bool PlotView::export_table(const QString& file) const {
    QFile out(file);
    if (data_.curves.empty() || !out.open(QIODevice::WriteOnly | QIODevice::Text)) return false;
    QTextStream text(&out);
    text << with_unit(data_.x_name, data_.x_unit);
    for (const auto& curve : data_.curves) text << ",\"" << with_unit(curve.name, curve.unit) << '"';
    text << '\n';
    const auto& x = data_.curves.front().x;
    for (std::size_t i = 0; i < x.size(); ++i) {
        text << QString::number(x[i], 'g', 12);
        for (const auto& curve : data_.curves) text << ',' << QString::number(curve.y[i], 'g', 12);
        text << '\n';
    }
    text.flush();
    return out.error() == QFile::NoError;
}

QRectF PlotView::area() const {
    return QRectF(rect()).adjusted(scaled(64), scaled(34), -scaled(20), -scaled(42));
}

void PlotView::paintEvent(QPaintEvent*) {
    QPainter paint(this);
    paint.setRenderHint(QPainter::Antialiasing);
    const Colours& c = colours();
    if (data_.curves.empty()) return;
    const QRectF box = area();
    const auto at = [&](double x, double y) {
        return QPointF(box.left() + (x - low_x_) / (high_x_ - low_x_) * box.width(),
                       box.bottom() - (y - low_y_) / (high_y_ - low_y_) * box.height());
    };
    QColor grid = c.line;
    grid.setAlpha(90);
    for (const double y :
         round_steps(low_y_, high_y_, std::max(2, static_cast<int>(box.height()) / scaled(40)))) {
        const double level = at(low_x_, y).y();
        paint.setPen(QPen(grid, 1));
        paint.drawLine(QPointF(box.left(), level), QPointF(box.right(), level));
        paint.setPen(c.hint);
        paint.drawText(QRectF(0, level - 12, box.left() - 8, 24), Qt::AlignRight | Qt::AlignVCenter,
                       QString::number(y, 'g', 4));
    }
    for (const double x :
         round_steps(low_x_, high_x_, std::max(2, static_cast<int>(box.width()) / scaled(90)))) {
        paint.setPen(c.hint);
        paint.drawText(QRectF(at(x, low_y_).x() - 50, box.bottom() + 4, 100, scaled(18)), Qt::AlignHCenter,
                       QString::number(x, 'g', 4));
    }
    paint.setPen(QPen(c.line, 1));
    paint.drawLine(box.bottomLeft(), box.bottomRight());
    paint.setPen(c.hint);
    paint.drawText(QRectF(box.left(), box.bottom() + scaled(20), box.width(), scaled(20)), Qt::AlignHCenter,
                   with_unit(data_.x_name, data_.x_unit));

    // The heads: the unit for one curve, or the names with their colours for several.
    double x = box.left();
    for (std::size_t i = 0; i < data_.curves.size(); ++i) {
        const auto& curve = data_.curves[i];
        const QString name = with_unit(curve.name, curve.unit);
        if (data_.curves.size() > 1) {
            paint.setPen(QPen(curve_colour(i), 3, Qt::SolidLine, Qt::RoundCap));
            paint.drawLine(QPointF(x, scaled(16)), QPointF(x + 16, scaled(16)));
            x += 24;
        }
        paint.setPen(c.text);
        paint.drawText(QPointF(x, scaled(16) + scaled(4)), name);
        x += QFontMetricsF(font()).horizontalAdvance(name) + 24;

        QPainterPath path;
        for (std::size_t n = 0; n < curve.x.size(); ++n) {
            n == 0 ? path.moveTo(at(curve.x[n], curve.y[n])) : path.lineTo(at(curve.x[n], curve.y[n]));
        }
        paint.setPen(QPen(curve_colour(i), 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        paint.setBrush(Qt::NoBrush);
        paint.drawPath(path);
    }
    draw_pointer(paint);
}

void PlotView::draw_pointer(QPainter& paint) const {
    if (!pointer_) return;
    const Colours& c = colours();
    const QRectF box = area();
    const auto& axis = data_.curves.front().x;
    const auto near = std::min_element(axis.begin(), axis.end(), [&](double a, double b) {
        return std::abs(a - *pointer_) < std::abs(b - *pointer_);
    });
    const auto row = static_cast<std::size_t>(near - axis.begin());
    const double x = box.left() + (*near - low_x_) / (high_x_ - low_x_) * box.width();
    paint.setPen(QPen(c.hint, 1));
    paint.drawLine(QPointF(x, box.top()), QPointF(x, box.bottom()));
    QStringList lines{data_.x_name + ": " + QString::number(*near, 'g', 5) + " " + data_.x_unit};
    for (std::size_t i = 0; i < data_.curves.size(); ++i) {
        const auto& curve = data_.curves[i];
        const double y = box.bottom() - (curve.y[row] - low_y_) / (high_y_ - low_y_) * box.height();
        paint.setPen(QPen(c.field, 2));
        paint.setBrush(curve_colour(i));
        paint.drawEllipse(QPointF(x, y), 5, 5);
        lines << curve.name + ": " + QString::number(curve.y[row], 'g', 5) + " " + curve.unit;
    }
    const QString text = lines.join('\n');
    QRectF note = QFontMetricsF(font())
                      .boundingRect(QRectF(0, 0, 600, 600), Qt::AlignLeft, text)
                      .adjusted(0, 0, 18, 12);
    note.moveTopLeft({x + 12 + note.width() > width() ? x - 12 - note.width() : x + 12, box.top()});
    paint.setPen(c.line);
    paint.setBrush(c.panel);
    paint.drawRoundedRect(note, 4, 4);
    paint.setPen(c.text);
    paint.drawText(note.adjusted(9, 6, 0, 0), Qt::AlignLeft, text);
}

void PlotView::mouseMoveEvent(QMouseEvent* event) {
    const QRectF box = area();
    const double x = event->position().x();
    pointer_.reset();
    if (!data_.curves.empty() && x >= box.left() && x <= box.right()) {
        pointer_ = low_x_ + (x - box.left()) / box.width() * (high_x_ - low_x_);
    }
    update();
}

void PlotView::leaveEvent(QEvent*) {
    pointer_.reset();
    update();
}

}  // namespace matrix::desktop
