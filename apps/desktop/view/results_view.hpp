#pragma once

#include <QMainWindow>
#include <QMenu>
#include <QPointer>
#include <QWidget>
#include <optional>
#include <string>
#include <vector>

#include "apps/desktop/view/scene_view.hpp"

class pqDataRepresentation;
class pqPipelineBrowserWidget;
class pqPipelineSource;
class pqPropertiesPanel;
class pqRenderView;

namespace matrix::desktop {

/// One value that a result holds, under a plain name.
struct ResultField {
    QString label;              ///< von Mises stress
    std::string array;          ///< von Mises stress (Pa)
    std::string unit;           ///< Pa, or empty
    bool on_points = true;
    int width = 1;              ///< numbers for each point or element
    std::vector<QString> parts;  ///< Overall size, X, Y, Z, or XX to XZ
};

/// Splits "stress (Pa)" into its plain name and unit, and names the parts.
ResultField describe_field(const std::string& array, int width, bool on_points);

/// A unit in which the largest value reads well, such as kPa for 200,000 Pa, and the factor from SI to it.
struct ShownUnit {
    std::string text;
    double factor = 1.0;
};
ShownUnit unit_for(const std::string& si_unit, double largest);

/// A result, coloured and moved, in a ParaView view. Every ParaView filter works on it.
class ResultsView : public QWidget {
    Q_OBJECT
  public:
    ResultsView(QMainWindow* window, QWidget* parent = nullptr);
    ~ResultsView() override;

    /// Opens a file with a reader that is known, so that no window asks which one. Answers a problem or nothing.
    std::optional<Problem> open_file(const QString& file, const QString& name);
    void close_file();
    [[nodiscard]] QString file() const { return file_; }

    [[nodiscard]] const std::vector<ResultField>& fields() const { return fields_; }
    /// Colours the result. Values are shown in a unit that reads well.
    void draw_field(int field, int part);
    [[nodiscard]] QString range_text() const { return range_text_; }
    void set_colours(const QString& preset);
    /// How many times larger the movement is drawn. 1 is the true size, and 0 the shape before.
    void set_deform(double factor);
    [[nodiscard]] bool can_deform() const { return !movement_.empty(); }
    void set_edges(bool on);
    void set_style(ViewStyle style);

    [[nodiscard]] QList<double> times() const;
    void set_time(double time);

    /// Fills a menu with all ParaView filters, or all its sources.
    static void fill_filters(QMenu& menu, QMainWindow* window);
    static void fill_sources(QMenu& menu, QMainWindow* window);
    /// Adds a filter to what is chosen in the Pipeline Browser, by ParaView's own name.
    bool apply_filter(const QString& name);

    void fit();
    void look_from(Direction direction);
    void restyle();
    bool save_picture(const QString& file, QSize size = {});
    /// Every value on every point or element, as CSV with units in the heads.
    std::optional<Problem> export_table(const QString& file);

    [[nodiscard]] pqPipelineBrowserWidget* pipeline() const { return pipeline_; }
    [[nodiscard]] pqPropertiesPanel* properties() const { return properties_; }
    [[nodiscard]] QWidget* view_widget() const;

  private:
    void read_fields();
    void update_legend(const QString& title);

    pqPipelineBrowserWidget* pipeline_ = nullptr;
    pqPropertiesPanel* properties_ = nullptr;
    QPointer<pqRenderView> view_;
    QPointer<pqPipelineSource> source_, moved_, shown_;
    QPointer<pqDataRepresentation> drawing_;
    ViewNotes* notes_ = nullptr;
    QString file_;
    std::vector<ResultField> fields_;
    std::string movement_;  ///< the array that moves the points
    QString range_text_;
    QString preset_ = "Viridis (matplotlib)";
};

}  // namespace matrix::desktop
