#include "adapters/commands/all_commands.hpp"

#include <mutex>

#include "adapters/commands/file_commands.hpp"
#include "adapters/commands/tool_commands.hpp"
#include "adapters/register.hpp"
#include "core/commands/project_commands.hpp"
#include "engine/commands/study_commands.hpp"

namespace matrix {

void add_all_commands() {
    static std::once_flag done;
    std::call_once(done, [] {
        add_project_commands();
        add_file_commands();
        add_study_commands();
        add_tool_commands();
        adapters::add_picture_and_sound_tools();
        add_render_commands();
    });
}

}  // namespace matrix
