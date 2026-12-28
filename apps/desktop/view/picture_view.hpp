#pragma once

#include <QLabel>
#include <QTimer>
#include <filesystem>
#include <optional>

#include "core/project/project.hpp"

namespace matrix::desktop {

/// Finished pictures in the middle of the Render page, and the picture so far while one is being made.
class PictureView : public QWidget {
    Q_OBJECT
  public:
    explicit PictureView(QWidget* parent = nullptr);

    /// Shows an item of the kind picture. Without one it shows nothing.
    void show_item(const std::optional<Item>& item, const std::filesystem::path& project);
    void set_time(double time);
    [[nodiscard]] QList<double> times() const { return times_; }
    [[nodiscard]] QString item() const { return item_; }
    [[nodiscard]] QString file() const { return file_; }  ///< of the picture that can be seen
    /// Looks for the picture so far of whatever is made in this project now.
    void watch(bool on);

  protected:
    void resizeEvent(QResizeEvent* event) override;

  private:
    void load(const QString& file, const QString& words);
    void fit();
    void look_for_preview();

    QLabel *picture_, *caption_;
    QPixmap whole_;
    std::filesystem::path project_;
    QString item_, file_, facts_;
    QStringList files_;
    QList<double> times_;
    QTimer clock_;
};

}  // namespace matrix::desktop
