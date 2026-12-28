#include "apps/desktop/layout.hpp"

#include <QApplication>
#include <QFile>
#include <QFont>
#include <QPalette>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QStyle>
#include <QStyleHints>
#include <algorithm>

#include "apps/desktop/text.hpp"
#include "core/project/project_io.hpp"
#include "core/settings/settings.hpp"

// The files of a static library are left out unless something asks for them. Qt wants this outside a
// namespace.
static void add_style_files() { Q_INIT_RESOURCE(window); }

namespace matrix::desktop {

namespace {

const Colours kDark{"#2a2d31", "#212428", "#1f2226", "#454b53", "#dfe2e6", "#a9afb7", "#4c9be8",
                    "#24507a", "#7fc98b", "#f0b64d", "#ff9a8f", "#373b45", "#24272b"};
const Colours kLight{"#f4f5f6", "#e4e7ea", "#ffffff", "#b4bac1", "#1d2125", "#555c64", "#1f6fb8",
                     "#cfe3f7", "#1f7a37", "#8a5a00", "#b3261e", "#ccd1d8", "#eceef0"};

bool light_now = false;
double scale_now = 1.0;

}  // namespace

const Colours& colours() { return light_now ? kLight : kDark; }
bool is_light() { return light_now; }
double text_scale() { return scale_now; }
int scaled(int pixels) { return static_cast<int>(pixels * scale_now + 0.5); }

void set_theme(bool light, double text_scale) {
    light_now = light;
    scale_now = std::clamp(text_scale, 1.0, 2.0);
    add_style_files();
    QFile file(":/style.qss");
    if (!file.open(QIODevice::ReadOnly)) return;
    QString style = QString::fromUtf8(file.readAll());
    // The style names each colour as @name(dark, light), and each size in pixels at 100 %.
    static const QRegularExpression colour(R"(@\((#\w+), (#\w+)\))");
    style.replace(colour, light ? "\\2" : "\\1");
    style.replace("@theme", light ? "light" : "dark");
    static const QRegularExpression size(R"((\d+)px)");
    QString sized;
    qsizetype from = 0;
    for (auto all = size.globalMatch(style); all.hasNext();) {
        const auto one = all.next();
        const int pixels = one.captured(1).toInt();
        sized += style.mid(from, one.capturedStart() - from);
        sized += QString::number(pixels > 2 ? scaled(pixels) : pixels) + "px";
        from = one.capturedEnd();
    }
    sized += style.mid(from);

    const Colours& c = colours();
    QPalette palette;
    palette.setColor(QPalette::Window, c.base);
    palette.setColor(QPalette::Base, c.field);
    palette.setColor(QPalette::AlternateBase, c.panel);
    palette.setColor(QPalette::Button, c.base);
    palette.setColor(QPalette::ToolTipBase, c.field);
    for (const auto role :
         {QPalette::WindowText, QPalette::Text, QPalette::ButtonText, QPalette::ToolTipText}) {
        palette.setColor(role, c.text);
    }
    palette.setColor(QPalette::PlaceholderText, c.hint);
    // ParaView's Python shell also writes in this colour, so it must be readable as text.
    palette.setColor(QPalette::Highlight, c.accent);
    palette.setColor(QPalette::HighlightedText, light ? Qt::white : c.panel);
    palette.setColor(QPalette::Link, c.accent);
    for (const auto role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText}) {
        palette.setColor(QPalette::Disabled, role, light ? QColor("#6d747c") : QColor("#8b9199"));
    }
    QApplication::setPalette(palette);
    QFont font("Inter");
    font.setFamilies({"Inter", "Noto Sans", "DejaVu Sans"});
    font.setPixelSize(scaled(13));
    QApplication::setFont(font);
    qApp->setStyleSheet(sized);
}

QSettings& window_settings() {
    static QSettings settings(
        QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/the-matrix/window.ini",
        QSettings::IniFormat);
    return settings;
}

bool light_wanted() {
    const auto theme = settings::value_of("appearance.theme");
    if (theme != "system") return theme == "light";
    return QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Light;
}

double text_scale_wanted() { return settings::value_of("appearance.text_size").get<double>() / 100; }

void keep_theme(bool light, double text_scale) {
    static_cast<void>(settings::write_setting("appearance.theme", light ? "light" : "dark"));
    static_cast<void>(settings::write_setting("appearance.text_size", 100 * text_scale));
}

QStringList recent_projects() {
    QStringList found;
    for (const auto& folder : project::recent_projects()) found << qs(folder);
    return found;
}

namespace {
QString key_of(const QString& folder) { return "opened/" + QString::fromLatin1(folder.toUtf8().toHex()); }
}  // namespace

QDateTime last_opened(const QString& folder) { return window_settings().value(key_of(folder)).toDateTime(); }

void remember_opening(const QString& folder) {
    window_settings().setValue(key_of(folder), QDateTime::currentDateTime());
}

FlowLayout::FlowLayout(QWidget* parent, int gap) : QLayout(parent), gap_(gap) {
    setContentsMargins(0, 0, 0, 0);
}

FlowLayout::~FlowLayout() { qDeleteAll(items_); }

QLayoutItem* FlowLayout::takeAt(int index) {
    return index >= 0 && index < items_.size() ? items_.takeAt(index) : nullptr;
}

QSize FlowLayout::minimumSize() const {
    QSize size;
    for (const auto* item : items_) size = size.expandedTo(item->minimumSize());
    const QMargins edge = contentsMargins();
    return size + QSize(edge.left() + edge.right(), edge.top() + edge.bottom());
}

void FlowLayout::setGeometry(const QRect& area) {
    QLayout::setGeometry(area);
    static_cast<void>(place(area, true));
}

int FlowLayout::place(const QRect& area, bool move) const {
    const QMargins edge = contentsMargins();
    const QRect inner = area.marginsRemoved(edge);
    int right_width = 0;
    int all_width = 0;
    for (int i = 0; i < items_.size(); ++i) {
        if (items_[i]->isEmpty()) continue;
        const int width = items_[i]->sizeHint().width() + gap_;
        all_width += width;
        if (right_from_ >= 0 && i >= right_from_) right_width += width;
    }
    const bool one_row = all_width - gap_ <= inner.width();
    int x = inner.x();
    int y = inner.y();
    int row = 0;
    for (int i = 0; i < items_.size(); ++i) {
        if (items_[i]->isEmpty()) continue;
        const QSize size = items_[i]->sizeHint().boundedTo(QSize(std::max(inner.width(), 1), 10000));
        if (one_row && i == right_from_) x = inner.x() + inner.width() - right_width + gap_;
        if (x > inner.x() && x + size.width() > inner.x() + inner.width()) {
            x = inner.x();
            y += row + gap_;
            row = 0;
        }
        if (move) items_[i]->setGeometry(QRect(QPoint(x, y), size));
        x += size.width() + gap_;
        row = std::max(row, size.height());
    }
    return y + row - area.y() + edge.bottom();
}

}  // namespace matrix::desktop
