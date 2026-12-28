#pragma once

namespace matrix {

/// ListTools, DescribeTool, CallTool, and the others that reach the outside tools.
void add_tool_commands();
/// ReadResult, FindValues, and the others that work on a finished run.
void add_result_commands();
/// SavePicture and Plot
void add_picture_commands();
/// NewCamera, RenderImage, and the others for pictures with true light
void add_render_commands();

}  // namespace matrix
