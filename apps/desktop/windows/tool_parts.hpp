#pragma once

#include <QComboBox>
#include <QDialog>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <map>

#include "apps/desktop/session.hpp"

namespace matrix::desktop {

/// Everything that a tool can put into a picture or sound, from the tool's own list: search it, fill it in,
/// and put it into an item of the project.
class ToolParts : public QDialog {
    Q_OBJECT
  public:
    struct Place {
        QString label;
        std::string item;  ///< ID
        std::string path;  ///< such as own.mitsuba.integrator
        std::string kind;  ///< of the parts that fit here. Empty: any
    };
    ToolParts(SessionLink& link, const std::string& tool, std::vector<Place> places,
              QWidget* parent = nullptr);

  private:
    void search();
    void show_part(const QString& name);
    void put();
    Outcome<Json> ask(const std::string& command, const Json& inputs);

    SessionLink& link_;
    std::string tool_;
    std::vector<Place> places_;
    QComboBox* place_;
    QLineEdit* words_;
    QListWidget* list_;
    QLabel *help_, *note_;
    QWidget* form_ = nullptr;
    QWidget* form_place_;
    Json part_ = Json::object();
    std::map<std::string, QLineEdit*> fields_;
};

}  // namespace matrix::desktop
