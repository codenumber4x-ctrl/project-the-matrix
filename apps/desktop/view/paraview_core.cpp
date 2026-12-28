#include "apps/desktop/view/paraview_core.hpp"

#include <pqActiveObjects.h>
#include <pqObjectBuilder.h>
#include <pqPVApplicationCore.h>
#include <pqParaViewBehaviors.h>
#include <pqServer.h>
#include <pqServerResource.h>

#include <QCoreApplication>
#include <memory>

namespace matrix::desktop::paraview_core {

namespace {
std::unique_ptr<pqPVApplicationCore> core;
pqServer* server = nullptr;
}  // namespace

bool started() { return server != nullptr; }

pqServer* start(QMainWindow* window) {
    if (server) return server;
    // ParaView gets no arguments. Ours are not meant for it.
    static std::string name = QCoreApplication::applicationName().toStdString();
    static char* arguments[] = {name.data(), nullptr};
    static int count = 1;
    core = std::make_unique<pqPVApplicationCore>(count, arguments);

    // These would open questions or windows, load other people's settings, or fight with our own window.
    pqParaViewBehaviors::setEnableDefaultViewBehavior(false);
    pqParaViewBehaviors::setEnableApplyBehavior(false);  // the results view makes its own
    pqParaViewBehaviors::setEnableCommandLineOptionsBehavior(false);
    pqParaViewBehaviors::setEnablePersistentMainWindowStateBehavior(false);
    pqParaViewBehaviors::setEnableCrashRecoveryBehavior(false);
    pqParaViewBehaviors::setEnableAutoSaveBehavior(false);
    pqParaViewBehaviors::setEnableAutoLoadPluginXMLBehavior(false);
    pqParaViewBehaviors::setEnablePluginDockWidgetsBehavior(false);
    pqParaViewBehaviors::setEnablePluginActionGroupBehavior(false);
    pqParaViewBehaviors::setEnablePluginToolBarBehavior(false);
    pqParaViewBehaviors::setEnableVerifyRequiredPluginBehavior(false);
    pqParaViewBehaviors::setEnableCollaborationBehavior(false);
    pqParaViewBehaviors::setEnableUsageLoggingBehavior(false);
    pqParaViewBehaviors::setEnableMainWindowEventBehavior(false);
    pqParaViewBehaviors::setEnableUndoRedoBehavior(false);
    pqParaViewBehaviors::setEnableQuickLaunchShortcuts(false);
    pqParaViewBehaviors::setEnableCustomShortcutBehavior(false);
    pqParaViewBehaviors::setEnableLockPanelsBehavior(false);
    new pqParaViewBehaviors(window, core.get());  // they serve every window, so they end with ParaView

    server = core->getObjectBuilder()->createServer(pqServerResource("builtin:"));
    pqActiveObjects::instance().setActiveServer(server);
    return server;
}

void stop() {
    server = nullptr;
    core.reset();
}

}  // namespace matrix::desktop::paraview_core
