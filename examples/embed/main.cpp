// Minimal embedded host: open a game data directory, assemble the engine
// headlessly and report what it found. A real host adds a window/GL context and
// drives Tick-like frames; see docs/embedding.md.
#include "core/engine_context.h"
#include "render/compositor.h"   // stage size + the drawing surface

#include <cstdio>
#include <string>

int main(int argc, char **argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: embed <game-dir|pack.pfs> [save-dir]\n");
        return 2;
    }
    const std::string data_dir = argv[1];
    const std::string save_dir = argc > 2 ? argv[2] : std::string();

    artc::EngineContext ctx;
    if (!ctx.Open(data_dir, "windows", {}, save_dir)) {
        std::fprintf(stderr, "open failed: %s\n", data_dir.c_str());
        return 1;
    }
    // Headless assembly: no GL context in this example, so no compositor.
    if (!ctx.Start(/*with_compositor=*/false)) {
        std::fprintf(stderr, "start failed (headless assembly)\n");
        return 1;
    }
    const auto &comp = ctx.compositor();
    std::printf("opened=%d started=%d stage=%dx%d\n", ctx.Opened() ? 1 : 0,
                ctx.Started() ? 1 : 0, comp.StageWidth(), comp.StageHeight());
    return 0;
}
