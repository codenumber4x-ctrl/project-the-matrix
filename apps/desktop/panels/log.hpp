#pragma once

#include <QPlainTextEdit>

#include "apps/desktop/session.hpp"

namespace matrix::desktop {

/// What happened in this window, one line after another.
class LogPanel : public QPlainTextEdit {
    Q_OBJECT
  public:
    explicit LogPanel(SessionLink& link, QWidget* parent = nullptr);
    void add(const QString& level, const QString& text);
};

}  // namespace matrix::desktop
