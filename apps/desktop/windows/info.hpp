#pragma once

#include <QDialog>
#include <QStringList>

#include "core/commands/command.hpp"

namespace matrix::desktop {

/// A window with a list that can be searched. It never waits for an answer.
QDialog* show_table(QWidget* parent, const QString& title, const QString& help, const QStringList& heads,
                    const QList<QStringList>& rows);
/// Text to read.
QDialog* show_text(QWidget* parent, const QString& title, const QString& text, bool code = false);
/// The answer of a command, as names and values.
QDialog* show_answer(QWidget* parent, const QString& title, const Json& value);

/// Every command with its command line and Python form.
QDialog* show_reference(QWidget* parent);

}  // namespace matrix::desktop
