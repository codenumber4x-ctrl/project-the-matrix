#pragma once

#include <QDateTime>
#include <QElapsedTimer>
#include <QObject>
#include <QStringList>
#include <QTimer>
#include <atomic>
#include <functional>
#include <memory>
#include <thread>
#include <vector>

#include "core/commands/session.hpp"

namespace matrix::desktop {

/// One long command, running beside the window.
struct Job {
    enum class State { kRunning, kFinished, kFailed, kStopped };

    int number = 0;
    Command command;
    std::filesystem::path project;  ///< that was open when it began
    QString label;
    State state = State::kRunning;
    double share = -1.0;  ///< from 0 to 1, below 0 when unknown
    QString text;
    QDateTime started;
    double seconds = 0.0;
    Problem problem;  ///< when it failed

    std::shared_ptr<Progress> progress = std::make_shared<Progress>();
    std::atomic<bool> cancelled{false};  ///< by the user. Else a stop only means that nobody watches any more
    QElapsedTimer clock;
    std::thread thread;
};

/// The window's only way to the project. Every signal comes on the window's thread.
class SessionLink : public QObject {
    Q_OBJECT
  public:
    using Then = std::function<void(const Outcome<Result>&)>;

    explicit SessionLink(Session& session, QObject* parent = nullptr);
    ~SessionLink() override;

    [[nodiscard]] Session& session() const { return session_; }

    /// Does an action. A long one gets a thread and a line in Jobs, so this returns at once.
    void run(const Command& command, const Then& then = {});
    void undo(int steps = 1);
    void redo(int steps = 1);
    void open(const QString& folder);
    void close();

    [[nodiscard]] const std::vector<std::unique_ptr<Job>>& jobs() const { return jobs_; }
    [[nodiscard]] int running() const;
    void stop(int number);
    /// Forgets the last failure, because the user has seen it.
    void clear_failure();
    [[nodiscard]] const Job* last_failure() const { return failure_.get(); }

  signals:
    void changed(const QStringList& ids);  ///< empty: read everything again
    void opened();                         ///< another project, or none
    void jobs_changed();
    void acted(const QString& python, const QString& label);  ///< one action worked
    void failed(const QString& label, const Problem& problem);
    void warned(const QString& label, const Problem& problem);
    void reported(const QString& label, const Json& value);  ///< the answer of a command that changes nothing

  private:
    /// Shows again how the runs of a project go that were started earlier.
    void watch_runs();
    void finish(const Command& command, const Outcome<Result>& outcome, const Then& then);
    void fail(const Command& command, const Problem& problem);
    void tell(const Outcome<Result>& outcome, const char* label);

    Session& session_;
    int token_ = 0;
    int count_ = 0;
    std::vector<std::unique_ptr<Job>> jobs_;
    std::unique_ptr<Job> failure_;
    QTimer gather_;  ///< many changes in a row become one
    QStringList ids_;
    bool all_ = false;
};

/// What the user has chosen. One selection for the outline, the 3D view, and the details.
class Selection : public QObject {
    Q_OBJECT
  public:
    using QObject::QObject;
    [[nodiscard]] const QStringList& ids() const { return ids_; }
    void set(const QStringList& ids) {
        if (ids == ids_) return;
        ids_ = ids;
        emit changed();
    }

  signals:
    void changed();

  private:
    QStringList ids_;
};

/// The Python line that does the same as this action.
QString show_as_python(const Command& command);
/// The same with "..." for each input that must be given.
QString show_as_python(const CommandInfo& info);

}  // namespace matrix::desktop
