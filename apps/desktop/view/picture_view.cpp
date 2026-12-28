#include "apps/desktop/view/picture_view.hpp"

#include <QVBoxLayout>
#include <algorithm>

#include "apps/desktop/layout.hpp"
#include "apps/desktop/text.hpp"
#include "core/files/atomic_write.hpp"

namespace matrix::desktop {

namespace fs = std::filesystem;

PictureView::PictureView(QWidget* parent) : QWidget(parent), picture_(new QLabel), caption_(new QLabel) {
    auto* rows = new QVBoxLayout(this);
    rows->setContentsMargins(0, 0, 0, 0);
    picture_->setObjectName("picture");
    picture_->setAlignment(Qt::AlignCenter);
    picture_->setMinimumSize(1, 1);
    picture_->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    picture_->setAccessibleName(tr("Picture"));
    caption_->setObjectName("picture_caption");
    caption_->setProperty("role", "hint");
    caption_->setAlignment(Qt::AlignCenter);
    rows->addWidget(picture_, 1);
    rows->addWidget(caption_);
    clock_.setInterval(500);
    connect(&clock_, &QTimer::timeout, this, &PictureView::look_for_preview);
}

void PictureView::show_item(const std::optional<Item>& item, const fs::path& project) {
    project_ = project;
    item_ = item ? qs(item->id) : QString();
    files_.clear();
    times_.clear();
    if (!item) return load({}, tr("No picture yet"));
    const auto text = files::read_all(project / item->file / "picture.json");
    const Json record = text ? Json::parse(text.value(), nullptr, false) : Json();
    if (!record.is_object()) return load({}, tr("The files of %1 are missing").arg(qs(item->name)));
    for (const auto& one : record["pictures"]) {
        files_ << qs(project / one["picture"].get<std::string>());
        times_ << (one["time_s"].is_null() ? static_cast<double>(times_.size())
                                           : one["time_s"].get<double>());
    }
    facts_ = tr("%1, %2 rays for each point, %3 %4")
                 .arg(qs(item->name))
                 .arg(record["rays"].get<int>())
                 .arg(qs(record["renderer"].get<std::string>()), qs(record["version"].get<std::string>()));
    if (!files_.isEmpty()) load(files_.last(), facts_);
}

void PictureView::set_time(double time) {
    if (files_.isEmpty()) return;
    const auto near = std::ranges::min_element(times_, {}, [&](double one) { return std::abs(one - time); });
    const auto number = near - times_.begin();
    load(files_[number], facts_ + ", " + tr("%1 s").arg(times_[number], 0, 'f', 3));
}

void PictureView::load(const QString& file, const QString& words) {
    file_ = file;
    whole_ = file.isEmpty() ? QPixmap() : QPixmap(file);
    caption_->setText(words);
    fit();
}

void PictureView::fit() {
    picture_->setPixmap(whole_.isNull()
                            ? QPixmap()
                            : whole_.scaled(picture_->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
}

void PictureView::resizeEvent(QResizeEvent*) { fit(); }

void PictureView::watch(bool on) {
    if (on && !clock_.isActive()) clock_.start();
    if (!on) clock_.stop();
}

void PictureView::look_for_preview() {
    std::error_code failed;
    fs::path newest;
    fs::file_time_type time;
    for (const auto& run : fs::directory_iterator(project_ / "runs", failed)) {
        const auto file = run.path() / "preview.png";
        const auto written = fs::last_write_time(file, failed);
        if (!failed && (newest.empty() || written > time)) newest = file, time = written;
    }
    if (!newest.empty()) load(qs(newest), tr("The picture so far"));
}

}  // namespace matrix::desktop
