#include "apps/desktop/session.hpp"

#include <QMetaObject>
#include <QPointer>
#include <algorithm>
#include <chrono>

#include "apps/desktop/text.hpp"

namespace matrix::desktop {
namespace {

bool is_run(const Command& command) {
    return (command.name == "RunStudy" && !command.inputs.contains("wait")) || command.name == "WatchRun";
}

/// A run goes on in the engine when the window closes, so the window starts it and only watches.
Outcome<Result> follow_run(Session& session, const Command& command, Job& job) {
    Json run = command.inputs.value("run", Json());
    if (command.name == "RunStudy") {
        Command start = command;
        start.inputs["wait"] = false;
        auto started = session.execute(start, job.progress.get());
        if (!started) return started;
        const Json& value = started.value().value;
        run = value["run"].is_null() ? value["folder"] : value["run"];
    }
    auto seen = session.execute({"WatchRun", {{"run", run}}}, job.progress.get());
    if (job.cancelled) seen = session.execute({"StopRun", {{"run", run}}});
    if (!seen || job.cancelled) return seen;
    const Json& error = seen.value().value["error"];
    if (error.is_null()) return seen;
    if (seen.value().value["state"] == "stopped") job.cancelled = true;  // from somewhere else
    return Problem{error["code"], error["text"], error["fix"]};
}

}  // namespace

SessionLink::SessionLink(Session& session, QObject* parent) : QObject(parent), session_(session) {
    gather_.setSingleShot(true);
    gather_.setInterval(30);
    connect(&gather_, &QTimer::timeout, this, [this] {
        const QStringList ids = all_ ? QStringList() : ids_;
        ids_.clear();
        all_ = false;
        emit changed(ids);
    });
    token_ = session_.subscribe([this](const ChangeEvent& event) {
        // This runs on the thread that made the change.
        QStringList ids;
        for (const auto& id : event.items) ids << qs(id);
        const bool other = event.command == "open" || event.command == "close";
        QMetaObject::invokeMethod(
            this,
            [this, ids, other] {
                if (other) {
                    emit opened();
                    watch_runs();
                }
                if (ids.isEmpty()) all_ = true;
                ids_ += ids;
                if (!gather_.isActive()) gather_.start();
            },
            Qt::QueuedConnection);
    });
}

void SessionLink::watch_runs() {
    // This comes a little after the project was opened, so a run of this project may be watched already.
    bool watched = false;
    for (const auto& job : jobs_) {
        if (job->state != Job::State::kRunning || !is_run(job->command)) continue;
        if (job->project == session_.folder()) {
            watched = true;
        } else {
            job->progress->stop = true;  // it goes on without this window
        }
    }
    if (watched) return;
    for (const auto& item : session_.items()) {
        if (item.kind == "run" && item.state == "running") run({"WatchRun", {{"run", item.id}}});
    }
}

SessionLink::~SessionLink() {
    session_.unsubscribe(token_);
    for (const auto& job : jobs_) job->progress->stop = true;
    for (const auto& job : jobs_) {
        if (job->thread.joinable()) job->thread.join();
    }
}

void SessionLink::run(const Command& command, const Then& then) {
    const CommandInfo* info = find_command(command.name);
    if (!info) {
        fail(command, {"E-NOTFOUND", command.name + " is not in this version", "Choose another action"});
        return;
    }
    if (!info->is_long) {
        finish(command, session_.execute(command), then);
        return;
    }
    auto job = std::make_unique<Job>();
    Job* now = job.get();
    now->number = ++count_;
    now->command = command;
    now->project = session_.folder();
    now->label = qs(info->label);
    now->started = QDateTime::currentDateTime();
    now->clock.start();
    now->progress->tell = [this, now, last = std::chrono::steady_clock::time_point()](
                              double share, const std::string& text) mutable {
        const auto time = std::chrono::steady_clock::now();
        if (share < 1.0 && time - last < std::chrono::milliseconds(50)) return;
        last = time;
        QMetaObject::invokeMethod(
            this,
            [this, now, share, text] {
                now->share = share;
                now->text = qs(text);
                now->seconds = static_cast<double>(now->clock.elapsed()) / 1000.0;
                emit jobs_changed();
            },
            Qt::QueuedConnection);
    };
    jobs_.push_back(std::move(job));
    clear_failure();
    emit jobs_changed();
    now->thread = std::thread([this, now, command, then] {
        auto outcome = std::make_shared<Outcome<Result>>(
            is_run(command) ? follow_run(session_, command, *now)
                            : session_.execute(command, now->progress.get()));
        QMetaObject::invokeMethod(
            this,
            [this, now, command, then, outcome] {
                now->thread.join();
                now->seconds = static_cast<double>(now->clock.elapsed()) / 1000.0;
                now->state = now->cancelled && (is_run(command) || !*outcome) ? Job::State::kStopped
                             : *outcome                                       ? Job::State::kFinished
                                                                              : Job::State::kFailed;
                if (*outcome) now->share = 1.0;
                if (!*outcome) now->problem = outcome->problem();
                emit jobs_changed();
                if (now->state != Job::State::kStopped) finish(command, *outcome, then);
            },
            Qt::QueuedConnection);
    });
}

void SessionLink::finish(const Command& command, const Outcome<Result>& outcome, const Then& then) {
    const CommandInfo* info = find_command(command.name);
    if (outcome) {
        clear_failure();
        emit acted(show_as_python(command), qs(info->label));
        for (const auto& warning : outcome.value().warnings) emit warned(qs(info->label), warning);
        if (!info->changes_project) emit reported(qs(info->label), outcome.value().value);
    } else {
        fail(command, outcome.problem());
    }
    if (then) then(outcome);
}

void SessionLink::fail(const Command& command, const Problem& problem) {
    const CommandInfo* info = find_command(command.name);
    failure_ = std::make_unique<Job>();
    failure_->command = command;
    failure_->label = info ? qs(info->label) : qs(command.name);
    failure_->state = Job::State::kFailed;
    failure_->problem = problem;
    emit failed(failure_->label, problem);
}

void SessionLink::clear_failure() {
    if (!failure_) return;
    failure_.reset();
    emit jobs_changed();
}

void SessionLink::tell(const Outcome<Result>& outcome, const char* label) {
    if (outcome) {
        emit acted(QStringLiteral("project.%1()").arg(QString::fromLatin1(label).toLower()), tr(label));
    } else {
        emit failed(tr(label), outcome.problem());
    }
}

void SessionLink::undo(int steps) { tell(session_.undo(steps), QT_TR_NOOP("Undo")); }
void SessionLink::redo(int steps) { tell(session_.redo(steps), QT_TR_NOOP("Redo")); }

void SessionLink::open(const QString& folder) {
    const auto outcome = session_.open(folder.toStdString());
    if (!outcome) {
        emit failed(tr("Open project"), outcome.problem());
        return;
    }
    emit acted(show_as_python({"OpenProject", {{"path", folder.toStdString()}}}), tr("Open project"));
    for (const auto& warning : outcome.value().warnings) emit warned(tr("Open project"), warning);
}

void SessionLink::close() { session_.close(); }

int SessionLink::running() const {
    return static_cast<int>(std::count_if(
        jobs_.begin(), jobs_.end(), [](const auto& job) { return job->state == Job::State::kRunning; }));
}

void SessionLink::stop(int number) {
    for (const auto& job : jobs_) {
        if (job->number != number || job->state != Job::State::kRunning) continue;
        job->cancelled = true;
        job->progress->stop = true;
        job->text = tr("Stopping");
        emit jobs_changed();
    }
}

}  // namespace matrix::desktop
