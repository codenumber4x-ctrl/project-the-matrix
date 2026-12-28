#pragma once

#include <vtkPolyData.h>
#include <vtkSmartPointer.h>

#include <QColor>
#include <QObject>
#include <atomic>
#include <filesystem>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "core/errors/outcome.hpp"
#include "core/project/project.hpp"

namespace matrix::desktop {

/// One part or mesh, ready to draw.
struct Shape {
    std::string id;
    std::string name;
    std::string kind;
    vtkSmartPointer<vtkPolyData> fine;
    vtkSmartPointer<vtkPolyData> rough;  ///< shown while the view turns, when the whole scene is large
    QColor colour;
    std::string problem;  ///< why it cannot be drawn
};

/// Reads the shape or mesh of an item, in metres.
Outcome<vtkSmartPointer<vtkPolyData>> read_shape(const std::filesystem::path& file, const std::string& unit);

/// bone, muscle, or another word that says what a part is. Empty when nothing says so.
std::string tissue_of(const Item& item);
QColor colour_of(const Item& item);

/// The file with the shape to draw, and its unit.
struct ShapeFile {
    std::filesystem::path path;
    std::string unit;
};
ShapeFile shape_file_of(const Item& item, const std::filesystem::path& project);

/// Reads many shapes beside the window, and hands them over in groups.
class ShapeLoader : public QObject {
    Q_OBJECT
  public:
    using QObject::QObject;
    ~ShapeLoader() override;

    /// Forgets what is still waiting, and reads these.
    void load(std::vector<Item> items, std::filesystem::path project);
    void stop();
    [[nodiscard]] bool busy() const { return left_ > 0; }

  signals:
    void loaded();  ///< take() has something
    void progress(int done, int all);

  public:
    std::vector<Shape> take();

  private:
    void work(int round);

    std::vector<std::thread> threads_;
    std::vector<Item> items_;
    std::filesystem::path project_;
    std::atomic<std::size_t> next_{0};
    std::atomic<int> left_{0};
    std::atomic<int> round_{0};
    std::mutex guard_;
    std::vector<Shape> done_;
    bool told_ = false;
};

}  // namespace matrix::desktop
