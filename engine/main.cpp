// The engine: runs studies for the window, the command line, and Python, and goes on when they end. Started
// by core/links as `matrix-engine SOCKET`. Its messages go to engine.log beside the socket. It starts itself
// again as `matrix-engine work` for each check and each run.
#include <signal.h>

#include <iostream>
#include <string_view>

#include "engine/jobs/worker.hpp"
#include "engine/service/serve.hpp"

int main(int count, char** words) {
    // A pipe or a file that takes no more is an answer, and not the end of this program.
    for (const int number : {SIGPIPE, SIGXFSZ}) ::signal(number, SIG_IGN);
    const std::string_view word = count == 2 ? words[1] : "";
    if (word == "work") return matrix::engine::work();
    if (word.starts_with('/')) return matrix::engine::serve(word);
    std::cerr << "The Matrix starts this program by itself. Use: matrix-engine SOCKET, with its full path\n";
    return 2;
}
