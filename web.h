// Small built-in web server for the live preview page. It only shows the display; nothing
// on the page can change the panels.
#pragma once

#include "colors.h"
#include "preview.h"

#include <atomic>

struct WebContext {
    FrameStore &frames;                     // Latest frame, for the preview
    FrameStore &sampleFrames;               // Latest off-screen sample plane screen
    std::atomic<double> &sampleWantedUntil; // The drawing loop renders samples until this time
    bool canSample;                         // Fonts loaded, so samples can be drawn
    const Colors &colors;                   // Colors from the command line
    std::string sshCommand;                 // Login command shown with the options; empty = a generic example
    std::string applyCommand;               // Installed script that sets colors in the service
    const std::atomic<bool> &running;       // The server stops when this turns false
};

// Serves the preview on the given port until ctx.running turns false. Blocks, so run it on
// its own thread. Returns false if the port could not be opened. Only GET requests:
//   GET /                the preview page
//   GET /frame           the latest frame: 2-byte width, 2-byte height (little-endian), then RGB bytes
//   GET /layers          the latest frame for recoloring: width, height, the colors it was drawn
//                        with (3 bytes each, in colorFields() order), then a role byte and a level
//                        byte per pixel. The pixel's color is colors[role - 1] * level / 255; role 0 is off.
//   GET /layers?view=sample  the same for an off-screen sample plane screen (never on the panels);
//                        empty in apps without one
//   GET /settings        the colors as JSON (in use and built-in defaults)
bool runWebServer(int port, WebContext ctx);
