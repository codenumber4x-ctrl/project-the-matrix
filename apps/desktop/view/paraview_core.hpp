#pragma once

#include <QMainWindow>

class pqPipelineSource;
class pqServer;

namespace matrix::desktop::paraview_core {

/// Starts ParaView inside this program, once. It takes a moment, so it waits until results or Python are
/// used. Widgets of ParaView can only be made after this.
pqServer* start(QMainWindow* window);
[[nodiscard]] bool started();
/// Ends it in the right order. Every ParaView widget must be gone or hidden.
void stop();

}  // namespace matrix::desktop::paraview_core
