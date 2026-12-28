#include "apps/desktop/icons.hpp"

#include <QCoreApplication>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>

#include "apps/desktop/layout.hpp"

namespace matrix::desktop {

namespace {

constexpr int kSize = 64;  // drawn large, and made smaller by Qt where needed

QPainterPath arrow_circle() {
    QPainterPath path;
    path.arcMoveTo(12, 12, 40, 40, 60);
    path.arcTo(12, 12, 40, 40, 60, 285);
    return path;
}

}  // namespace

StateLook look_of(const std::string& state) {
    const auto word = [](const char* text) { return QCoreApplication::translate("State", text); };
    const Colours& c = colours();
    if (state == "warning") return {word("Check"), c.warn};
    if (state == "missing") return {word("Missing"), c.warn};
    if (state == "out_of_date") return {word("Out of date"), c.hint};
    if (state == "running") return {word("Running"), c.accent};
    if (state == "failed") return {word("Failed"), c.bad};
    return {word("Ready"), c.good};
}

QIcon state_icon(const std::string& state) {
    QPixmap picture(kSize, kSize);
    picture.fill(Qt::transparent);
    QPainter paint(&picture);
    paint.setRenderHint(QPainter::Antialiasing);
    const QColor colour = look_of(state).colour;
    paint.setPen(QPen(colour, 7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    if (state == "warning") {
        paint.setBrush(colour);
        paint.drawPolygon(QPolygonF({{32, 13}, {54, 51}, {10, 51}}));
        paint.setPen(QPen(colours().panel, 6, Qt::SolidLine, Qt::RoundCap));
        paint.drawLine(32, 27, 32, 38);
        paint.drawPoint(32, 48);
    } else if (state == "missing") {
        paint.drawEllipse(14, 14, 36, 36);
    } else if (state == "out_of_date") {
        paint.drawPath(arrow_circle());
        paint.drawPolyline(QPolygonF({{42, 4}, {44, 17}, {31, 20}}));
    } else if (state == "running") {
        paint.setBrush(colour);
        paint.drawPolygon(QPolygonF({{18, 12}, {51, 32}, {18, 52}}));
    } else if (state == "failed") {
        paint.drawLine(17, 17, 47, 47);
        paint.drawLine(47, 17, 17, 47);
    } else {
        paint.drawPolyline(QPolygonF({{13, 34}, {26, 47}, {51, 19}}));
    }
    paint.end();
    return QIcon(picture);
}

QIcon colour_icon(const QColor& colour) {
    QPixmap picture(kSize, kSize);
    picture.fill(Qt::transparent);
    QPainter paint(&picture);
    paint.setRenderHint(QPainter::Antialiasing);
    paint.setPen(Qt::NoPen);
    paint.setBrush(colour);
    paint.drawEllipse(12, 12, 40, 40);
    paint.end();
    return QIcon(picture);
}

}  // namespace matrix::desktop
