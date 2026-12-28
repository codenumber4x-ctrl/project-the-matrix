#include "apps/desktop/panels/timeline.hpp"

#include <QHBoxLayout>

#include "apps/desktop/layout.hpp"

namespace matrix::desktop {

Timeline::Timeline(QWidget* parent)
    : QWidget(parent), play_(new QToolButton), slider_(new QSlider(Qt::Horizontal)), text_(new QLabel) {
    auto* row = new QHBoxLayout(this);
    row->setContentsMargins(scaled(8), scaled(6), scaled(8), scaled(6));
    row->setSpacing(scaled(10));
    play_->setText("▶");
    play_->setCheckable(true);
    play_->setAccessibleName(tr("Play"));
    play_->setToolTip(tr("Plays the saved moments one after another."));
    slider_->setAccessibleName(tr("Time"));
    slider_->setPageStep(5);
    row->addWidget(play_);
    row->addWidget(slider_, 1);
    row->addWidget(text_);
    clock_.setInterval(100);
    connect(&clock_, &QTimer::timeout, this,
            [this] { set_time((slider_->value() + 1) % static_cast<int>(times_.size())); });
    connect(play_, &QToolButton::toggled, this, &Timeline::play);
    connect(slider_, &QSlider::valueChanged, this, &Timeline::set_time);
    set_times({});
}

void Timeline::set_times(const QList<double>& times) {
    play_->setChecked(false);
    times_ = times;
    const bool many = times.size() > 1;
    play_->setEnabled(many);
    slider_->setEnabled(many);
    slider_->setRange(0, many ? static_cast<int>(times.size()) - 1 : 0);
    text_->setText(tr("One moment"));
    if (many) set_time(static_cast<int>(times.size()) - 1);
}

void Timeline::set_time(int step) {
    if (step < 0 || step >= times_.size()) return;
    if (slider_->value() != step) {
        slider_->setValue(step);  // comes back here
        return;
    }
    text_->setText(tr("%1 s of %2 s").arg(times_[step], 0, 'f', 3).arg(times_.last(), 0, 'f', 3));
    emit moved(times_[step]);
}

void Timeline::play(bool on) {
    play_->setText(on ? "❚❚" : "▶");
    if (on) {
        clock_.start();
    } else {
        clock_.stop();
    }
}

}  // namespace matrix::desktop
