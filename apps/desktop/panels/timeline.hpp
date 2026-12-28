#pragma once

#include <QLabel>
#include <QList>
#include <QSlider>
#include <QTimer>
#include <QToolButton>
#include <QWidget>

namespace matrix::desktop {

/// The shared time of the results: play, and move to one moment.
class Timeline : public QWidget {
    Q_OBJECT
  public:
    explicit Timeline(QWidget* parent = nullptr);

    void set_times(const QList<double>& times);
    void set_time(int step);
    [[nodiscard]] QSlider* slider() const { return slider_; }

  signals:
    void moved(double time);

  private:
    void play(bool on);

    QList<double> times_;
    QToolButton* play_;
    QSlider* slider_;
    QLabel* text_;
    QTimer clock_;
};

}  // namespace matrix::desktop
