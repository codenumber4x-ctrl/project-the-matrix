#pragma once

namespace matrix::engine {

/// From now on SIGTERM and SIGINT no longer end this program at once. Gives a file that can be read as soon
/// as one of them came, for poll(). Nobody reads it empty, so it stays that way.
int catch_end_signals();

/// The same as such a signal, from inside the program.
void ask_to_end();

}  // namespace matrix::engine
