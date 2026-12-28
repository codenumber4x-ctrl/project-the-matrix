#include "apps/desktop/view/view_notes.hpp"

#include <QPainter>
#include <cmath>

#include "apps/desktop/layout.hpp"

namespace matrix::desktop {

ViewNotes::ViewNotes(QWidget* view) : QWidget(view) {
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setAttribute(Qt::WA_NoSystemBackground);
    setFocusPolicy(Qt::NoFocus);
}

void ViewNotes::set_unit(const QString& unit, double metres) {
    unit_ = unit;
    unit_metres_ = metres;
    update();
}

void ViewNotes::set_scale(double metres_per_pixel) {
    if (metres_per_pixel == metres_per_pixel_) return;
    metres_per_pixel_ = metres_per_pixel;
    update();
}

void ViewNotes::set_text(const QString& text) {
    text_ = text;
    update();
}

void ViewNotes::set_measure(const QString& text) {
    measure_ = text;
    update();
}

double ViewNotes::bar_metres() const {
    // 1, 2, or 5 times a power of ten, not longer than about 130 pixels.
    const double most = metres_per_pixel_ * scaled(130) / unit_metres_;
    const double power = std::pow(10.0, std::floor(std::log10(most)));
    const double first = most / power;
    return (first >= 5 ? 5 : first >= 2 ? 2 : 1) * power * unit_metres_;
}

QString ViewNotes::in_unit(double metres) const {
    return QString::number(metres / unit_metres_, 'g', 4) + " " + unit_;
}

QString ViewNotes::scale_text() const { return metres_per_pixel_ > 0 ? in_unit(bar_metres()) : QString(); }

void ViewNotes::paintEvent(QPaintEvent*) {
    QPainter paint(this);
    paint.setRenderHint(QPainter::Antialiasing);
    const Colours& c = colours();
    const auto note = [&](const QString& text, QPoint place, const QColor& colour) {
        if (text.isEmpty()) return;
        const QFontMetrics size(font());
        QRect box = size.boundingRect(QRect(0, 0, width(), height()), Qt::AlignLeft, text);
        box.moveTopLeft(place);
        QColor back = c.panel;
        back.setAlpha(215);
        paint.setPen(Qt::NoPen);
        paint.setBrush(back);
        paint.drawRoundedRect(box.adjusted(-8, -4, 8, 4), 4, 4);
        paint.setPen(colour);
        paint.drawText(box, Qt::AlignLeft, text);
    };
    const int edge = scaled(16);
    note(text_, {edge, scaled(14)}, c.text);
    note(measure_, {edge, scaled(14) + (text_.isEmpty() ? 0 : scaled(34))}, c.accent);
    if (metres_per_pixel_ <= 0) return;
    const int length = static_cast<int>(bar_metres() / metres_per_pixel_);
    const int right = width() - edge;
    const int y = height() - scaled(18);
    paint.setPen(QPen(c.text, 2));
    paint.drawLine(right - length, y, right, y);
    paint.drawLine(right - length, y - 5, right - length, y);
    paint.drawLine(right, y - 5, right, y);
    paint.drawText(QRect(right - length - 100, y - scaled(26), length + 200, scaled(20)),
                   Qt::AlignHCenter | Qt::AlignBottom, scale_text());
}

}  // namespace matrix::desktop
