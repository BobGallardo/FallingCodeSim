#include "led-matrix-c.h"
#include "led-matrix.h" // C++ API, used to draw through the preview mirror
#include "colors.h"
#include "preview.h"
#include "web.h"
#include <atomic>
#include <csignal>
#include <thread>
#include <cstdlib> // For atoi, atof, and rand
#include <cstring> // For strcmp
#include <unistd.h> // For usleep
#include <string>
#include <vector>
#include <iostream>
#include <time.h>   // For srand(time(NULL))

// Global parameters with default values and their ranges
int matrixWidth = 64;                          // Width of one LED matrix panel
int matrixHeight = 64;                         // Height of one LED matrix panel
int chainedMatrix = 1;                         // Number of chained matrix panels
int parallelChains = 1;                        // Number of parallel chains (1-3)
int canvasWidth = 0;                           // Full display width, read from the library after setup
int canvasHeight = 0;                          // Full display height, read from the library after setup
int maxCharacters = 100;                       // Maximum number of characters to display
float fallSpeed = 3;                           // Base speed for falling characters (min: 1, max: 100)
int fallSpeedVariance = 25;                    // Speed variance (min: 0, max: 100)
int fallSpeedEffect = 100;                     // Percentage of characters affected by speed variance (min: 0, max: 100)
int tailLength = 25;                           // Default length of the trails behind characters (min: 1, max: 50)
int tailLengthVariance = 25;                   // Tail length variance as a percentage (min: 0, max: 100)
int tailLengthEffect = 100;                    // Percentage of characters affected by tail length variance
Colors colors;                                 // Rain color (default: the original green)
int webPort = 0;                               // Port for the live preview web page; 0 = off
std::string webSshCommand;                     // Login command the preview page shows; empty = a generic example

static std::atomic<bool> running(true);
static void onSignal(int) { running = false; }

struct Character {
    int x, y;                                   // Position of the character
    int tailLength;                             // Length of the trailing effect
    float fallSpeed;                            // Speed at which the character falls
};

std::vector<Character> characters;              // Vector to hold all characters

void printHelp() {
    std::cout << "Falling Code Simulation\n"
              << "Usage (run with sudo for necessary privileges):\n"
              << "  sudo ./falling-code [options]\n"
              << "Options:\n"
              << "  --width [value]                 Set the width of one LED panel (default: 64)\n"
              << "  --height [value]                Set the height of one LED panel (default: 64)\n"
              << "  --chained-matrix [value]        Set the number of chained matrix panels (default: 1)\n"
              << "  --parallel [value]              Set the number of parallel chains (1-3, default: 1)\n"
              << "  --max-chars [value]             Set the maximum number of characters (1-1000, default: 100)\n"
              << "  --speed [value]                 Set the base speed for falling characters (1-100, default: 3)\n"
              << "  --speed-variance [value]        Set the speed variance (0-100, default: 25)\n"
              << "  --speed-effect [value]          Set the percentage of characters affected by speed variance (0-100, default: 100)\n"
              << "  --tail-length [value]           Set the default length of the trails (1-50, default: 25)\n"
              << "  --tail-length-variance [value]  Set the tail length variance as a percentage (0-100, default: 25)\n"
              << "  --tail-length-effect [value]    Set the percentage of characters affected by tail length variance (0-100, default: 100)\n"
              << "  --rain-color [hex]              Set the color of the falling code, RRGGBB (default: 00ff00)\n"
              << "  --web-port [port]               Serve a live preview of the display at http://<pi>:<port>/,\n"
              << "                                  where colors can be tried without changing the panels (default: 0 = off)\n"
              << "  --web-ssh-command [text]        Login command the page shows in its steps for applying the color\n"
              << "                                  (default: ssh <your-user>@<the address you browsed to>)\n"
              << "  --help                          Display this help and exit\n"
              << "Panel layout:\n"
              << "  Any --led-* option is passed to the rpi-rgb-led-matrix library. Use\n"
              << "  --led-pixel-mapper to arrange panels, e.g. \"U-mapper\" or \"Rotate:90\".\n"
              << "Examples:\n"
              << "  sudo ./falling-code --speed 20 --tail-length 15 --speed-variance 30\n"
              << "  sudo ./falling-code --max-chars 100 --speed-effect 50 --tail-length-effect 75\n"
              << "  sudo ./falling-code --chained-matrix 2 --rain-color 00c8ff --web-port 8080\n"
              << "  sudo ./falling-code --width 64 --height 64 --chained-matrix 2 --max-chars 100 --speed 3 --speed-variance 25 --speed-effect 100 --tail-length 25 --tail-length-variance 25 --tail-length-effect 100\n";
}

// Function to parse command-line arguments
void parseArguments(int argc, char **argv) {
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--help") == 0) {
            printHelp();
            exit(0);
        } else if (strcmp(argv[i], "--width") == 0 && i + 1 < argc) matrixWidth = atoi(argv[++i]);
        else if (strcmp(argv[i], "--height") == 0 && i + 1 < argc) matrixHeight = atoi(argv[++i]);
        else if (strcmp(argv[i], "--max-chars") == 0 && i + 1 < argc) maxCharacters = atoi(argv[++i]);
        else if (strcmp(argv[i], "--speed") == 0 && i + 1 < argc) fallSpeed = atof(argv[++i]);
        else if (strcmp(argv[i], "--tail-length") == 0 && i + 1 < argc) tailLength = atoi(argv[++i]);
        else if (strcmp(argv[i], "--tail-length-variance") == 0 && i + 1 < argc) tailLengthVariance = atoi(argv[++i]);
        else if (strcmp(argv[i], "--tail-length-effect") == 0 && i + 1 < argc) tailLengthEffect = atoi(argv[++i]);
        else if (strcmp(argv[i], "--speed-variance") == 0 && i + 1 < argc) fallSpeedVariance = atoi(argv[++i]);
        else if (strcmp(argv[i], "--speed-effect") == 0 && i + 1 < argc) fallSpeedEffect = atoi(argv[++i]);
        else if (strcmp(argv[i], "--chained-matrix") == 0 && i + 1 < argc) chainedMatrix = atoi(argv[++i]);
        else if (strcmp(argv[i], "--parallel") == 0 && i + 1 < argc) parallelChains = atoi(argv[++i]);
        else if (strcmp(argv[i], "--web-port") == 0 && i + 1 < argc) webPort = atoi(argv[++i]);
        else if (strcmp(argv[i], "--web-ssh-command") == 0 && i + 1 < argc) webSshCommand = argv[++i];
        else if (strcmp(argv[i], "--rain-color") == 0 && i + 1 < argc) {
            const char *value = argv[++i];
            if (!parseHexColor(value, colors.rain))
                std::cerr << "--rain-color needs 6 hex digits like 00ff00; got \"" << value << "\", keeping "
                          << toHex(colors.rain) << std::endl;
        }
        else if (strncmp(argv[i], "--led-", 6) == 0) continue; // Handled by the LED library
        else std::cerr << "Unknown option or missing value for: " << argv[i] << std::endl;
    }
    if (webPort < 0 || webPort > 65535) {
        std::cerr << "--web-port must be 1-65535; preview turned off." << std::endl;
        webPort = 0;
    }
}

// Initializes the characters with random positions, tail lengths, and fall speeds
void initCharacters() {
    srand(time(NULL)); // Seed for random number generation
    characters.resize(maxCharacters);
    for (auto &character : characters) {
        character.x = rand() % canvasWidth;
        character.y = -(rand() % canvasHeight);
        // Apply tail length variance based on tailLengthEffect
        character.tailLength = tailLength;
        if (rand() % 100 < tailLengthEffect) {
            float tailVariance = 1.0f + (rand() % (2 * tailLengthVariance + 1) - tailLengthVariance) / 100.0f;
            character.tailLength = static_cast<int>(tailLength * tailVariance);
        }
        if (character.tailLength < 1) character.tailLength = 1; // a zero-length trail would divide by zero when drawn

        // Apply speed variance based on fallSpeedEffect
        if (rand() % 100 < fallSpeedEffect) {
            float speedAdjustment = 1.0f + (rand() % (2 * fallSpeedVariance + 1) - fallSpeedVariance) / 100.0f;
            character.fallSpeed = fallSpeed * speedAdjustment;
        } else {
            character.fallSpeed = fallSpeed;
        }
    }
}

// Updates and draws each character on the matrix
void updateAndDrawCharacters(rgb_matrix::Canvas *canvas) {
    MirrorCanvas *mirror = dynamic_cast<MirrorCanvas *>(canvas); // Set when the preview page is on
    for (auto &character : characters) {
        character.y += character.fallSpeed;
        if (character.y - character.tailLength > canvasHeight) {
            character.y = -character.tailLength;
            character.x = rand() % canvasWidth;
        }

        for (int j = 0; j < character.tailLength; ++j) {
            int tailY = character.y - j;
            if (tailY < 0 || tailY >= canvasHeight) continue;
            int intensity = (255 * (character.tailLength - j)) / character.tailLength;
            if (mirror) mirror->mark(kRoleRain, static_cast<uint8_t>(intensity));
            canvas->SetPixel(character.x, tailY, colors.rain.r * intensity / 255, colors.rain.g * intensity / 255,
                             colors.rain.b * intensity / 255);
        }
    }
}

// Main function
int main(int argc, char **argv) {
    struct RGBLedMatrixOptions options;
    struct RGBLedMatrix *matrix;
    struct LedCanvas *offscreen_canvas;
    memset(&options, 0, sizeof(options));

    parseArguments(argc, argv); // Parse command-line arguments first so they reach the library

    options.rows = matrixHeight;
    options.cols = matrixWidth;
    options.chain_length = chainedMatrix;
    options.parallel = parallelChains;

    matrix = led_matrix_create_from_options(&options, &argc, &argv);
    if (matrix == NULL) {
        std::cerr << "Could not initialize matrix. Make sure you're running with appropriate permissions.\n";
        return 1;
    }

    offscreen_canvas = led_matrix_create_offscreen_canvas(matrix);
    // Size of the whole display after chaining, parallel chains and pixel mappers (e.g. rotation)
    led_canvas_get_size(offscreen_canvas, &canvasWidth, &canvasHeight);
    initCharacters(); // Initialize characters

    signal(SIGINT, onSignal);   // Stop cleanly on Ctrl+C or systemctl stop
    signal(SIGTERM, onSignal);

    // Live preview: draw through a mirror that keeps a copy of each frame for the web page.
    MirrorCanvas mirror(canvasWidth, canvasHeight);
    FrameStore frames;
    FrameStore noSamples;                 // This app has no sample screen
    std::atomic<double> sampleWantedUntil(0);
    std::thread webThread;
    if (webPort > 0)
        webThread = std::thread([&] { runWebServer(webPort, WebContext{frames, noSamples, sampleWantedUntil, false, colors, webSshCommand, "falling-code-colors", running}); });

    while (running) {
        // The C API's LedCanvas is the library's FrameCanvas, so the C++ drawing calls can use it.
        rgb_matrix::Canvas *panel = reinterpret_cast<rgb_matrix::FrameCanvas *>(offscreen_canvas);
        mirror.setTarget(panel);
        rgb_matrix::Canvas *draw = webPort > 0 ? static_cast<rgb_matrix::Canvas *>(&mirror) : panel;

        draw->Clear();
        updateAndDrawCharacters(draw); // Update and draw characters
        if (webPort > 0) frames.publish(mirror, colors);
        offscreen_canvas = led_matrix_swap_on_vsync(matrix, offscreen_canvas); // Swap the offscreen canvas to display the updated frame
        usleep(50000); // Sleep to control the update rate
    }

    if (webThread.joinable()) webThread.join();
    led_matrix_delete(matrix); // Clean up (clears the panels)
    return 0;
}
