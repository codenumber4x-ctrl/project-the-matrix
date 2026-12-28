#include "engine/jobs/lines.hpp"

#include <unistd.h>

#include <array>
#include <cerrno>

namespace matrix::engine {

Json as_json(const Order& order) {
    const auto& [file, folder, project, cores, allow_holes, mesh] = order.study;
    return {{"task", order.task},
            {"study", file.string()},
            {"folder", folder.string()},
            {"project", project.folder.string()},
            {"items", validation::items_as_json(project.items)},
            {"cores", cores},
            {"allow_holes", allow_holes},
            {"mesh", mesh.string()}};
}

Order order_from_json(const Json& line) {
    const auto text = [&](const char* name) { return line.at(name).get<std::string>(); };
    return {text("task"),
            {.study = text("study"),
             .folder = text("folder"),
             .project = {text("project"), validation::items_from_json(line.at("items"))},
             .cores = line.at("cores"),
             .allow_holes = line.at("allow_holes"),
             .mesh = text("mesh")}};
}

Json as_json(const Problem& problem) {
    return {{"code", problem.code}, {"text", problem.text}, {"fix", problem.fix}};
}

Problem problem_from_json(const Json& problem) {
    return {problem.at("code"), problem.at("text"), problem.at("fix")};
}

Json as_json(const std::vector<validation::Mistake>& mistakes) {
    Json list = Json::array();
    for (const auto& one : mistakes) list.push_back(validation::as_json(one));
    return list;
}

std::vector<validation::Mistake> mistakes_from_json(const Json& mistakes) {
    std::vector<validation::Mistake> list;
    for (const auto& one : mistakes) list.push_back(validation::mistake_from_json(one));
    return list;
}

Json as_json(const links::RunProgress& progress) {
    return {{"step", progress.step}, {"share", progress.share}, {"text", progress.text}};
}

bool send_line(int file, const Json& line) {
    // Messages of a solver may hold anything. JSON holds only UTF-8.
    const std::string text = line.dump(-1, ' ', false, Json::error_handler_t::replace) + "\n";
    std::string_view rest = text;
    while (!rest.empty()) {
        const auto written = ::write(file, rest.data(), rest.size());
        if (written < 0 && errno == EINTR) continue;
        if (written <= 0) return false;
        rest.remove_prefix(static_cast<std::size_t>(written));
    }
    return true;
}

bool LineReader::read_more() {
    std::array<char, 65536> piece;
    ssize_t count = 0;
    do {
        count = ::read(file_, piece.data(), piece.size());
    } while (count < 0 && errno == EINTR);
    if (count <= 0) return false;
    text_.append(piece.data(), static_cast<std::size_t>(count));
    return true;
}

std::optional<Json> LineReader::next() {
    const auto end = text_.find('\n');
    if (end == std::string::npos) return std::nullopt;
    auto line = Json::parse(text_.begin(), text_.begin() + static_cast<std::ptrdiff_t>(end), nullptr, false);
    text_.erase(0, end + 1);
    return line;
}

}  // namespace matrix::engine
