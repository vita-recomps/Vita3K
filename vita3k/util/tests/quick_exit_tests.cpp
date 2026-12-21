#include "quick_exit.h"

using namespace std::chrono_literals;

int main() {
    game_frontend::QuickExitHold hold;
    const auto t = std::chrono::steady_clock::time_point{};
    if (hold.update(1, t, true) || hold.update(1, t + 999ms, true))
        return 1;
    // Switching pads or disconnecting must restart the timer.
    if (hold.update(2, t + 1s, true) || hold.update(0, t + 2s, true)
        || hold.update(1, t + 3s, true) || !hold.update(1, t + 4s, true))
        return 2;
    if (hold.update(1, t + 5s, true) || hold.update(1, t + 6s, false)
        || hold.update(1, t + 7s, true))
        return 3;
    // Holding inside settings cannot arm an exit on return to the game.
    if (hold.update(2, t + 8s, false) || hold.update(2, t + 10s, true))
        return 4;
    if (hold.update(0, t + 11s, true) || hold.update(2, t + 12s, true)
        || !hold.update(2, t + 13s, true))
        return 5;
    return 0;
}
