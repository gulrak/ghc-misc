#include <ghc/cprint.hpp>

#include <chrono>
#include <thread>

void fakeProgress(bool succeed)
{
    ghc::ProgressBar bar;
    for (int percent = 0; percent <= 100; percent += 2) {
        const char* phase = percent < 35 ? "warming up" : percent < 75 ? "running   " : "finishing ";
        const auto color = percent < 35 ? ghc::Color::YELLOW : percent < 75 ? ghc::Color::CYAN : ghc::Color::GREEN;
        bar.update(percent, color, phase);
        std::this_thread::sleep_for(std::chrono::milliseconds(35));
        if (!succeed && percent > 75) {
            bar.update(percent, ghc::Color::RED, "failed    ");
            break;
        }
    }
    bar.finish(succeed);
}

int main() {
    ghc::cprint(ghc::Color::BOLD, "Progress bar demo\n");

    fakeProgress(true);
    fakeProgress(false);

    ghc::cerror(ghc::Color::RED, "Mock check failed: register state mismatch\n");
    ghc::showDiff("R0:1234 R1:abcd D:42 DF:0", "R0:1234 R1:abce D:43 DF:0", std::cerr);

    ghc::cprint(ghc::Color::CYAN, "Done.\n");
}
