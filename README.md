# FallingCodeSim

## A simulation of falling code for a led matrix panel

[![View the example here](https://img.youtube.com/vi/EgAk3i24URg/0.jpg)](https://www.youtube.com/watch?v=EgAk3i24URg)

Usage (run with sudo for necessary privileges):

    sudo ./falling-code [options]

Options:

    --width [value]                 Set the width of one LED panel (default: 64)
    --height [value]                Set the height of one LED panel (default: 64)
    --chained-matrix [value]        Set the number of chained matrix panels (default: 1)
    --parallel [value]              Set the number of parallel chains (1-3, default: 1)
    --max-chars [value]             Set the maximum number of characters (1-1000, default: 100)
    --speed [value]                 Set the base speed for falling characters (1-100, default: 3)
    --speed-variance [value]        Set the speed variance (0-100, default: 25)
    --speed-effect [value]          Set the percentage of characters affected by speed variance (0-100, default: 100)
    --tail-length [value]           Set the default length of the trails (1-50, default: 25)
    --tail-length-variance [value]  Set the tail length variance as a percentage (0-100, default: 25)
    --tail-length-effect [value]    Set the percentage of characters affected by tail length variance (0-100, default: 100)
    --help                          Display this help and exit

Panel layout:

The animation fills the whole display, however many panels you use. `--width` and `--height` describe one panel, `--chained-matrix` and `--parallel` say how many there are, and any `--led-*` option is passed straight to the [rpi-rgb-led-matrix](https://github.com/hzeller/rpi-rgb-led-matrix#changing-parameters-via-command-line-flags) library. Use `--led-pixel-mapper` to arrange panels, for example `--led-pixel-mapper="U-mapper"` to stack a chain or `--led-pixel-mapper="Rotate:90"` to turn the display.

Examples:

    sudo ./falling-code --speed 20 --tail-length 15 --speed-variance 30
    sudo ./falling-code --max-chars 100 --speed-effect 50 --tail-length-effect 75
    sudo ./falling-code --chained-matrix 4 --led-pixel-mapper="U-mapper"
    sudo ./falling-code --width 64 --height 64 --chained-matrix 2 --max-chars 100 --speed 3 --speed-variance 25 --speed-effect 100 --tail-length 25 --tail-length-variance 25 --tail-length-effect 100

Prerequisites:

* Raspberry Pi
* Adafruit RGB Matrix Bonnet for Raspberry Pi [Adafruit](https://www.adafruit.com/product/3211)
* HUB75 type RGB matrices [Example devices](https://www.aliexpress.com/item/3256805021298783.html)

Includes: [led-matrix-c.h](https://github.com/hzeller/rpi-rgb-led-matrix)

## Build and run at boot

These steps assume the [rpi-rgb-led-matrix](https://github.com/hzeller/rpi-rgb-led-matrix) library is built in `~/rpi-rgb-led-matrix` (for example with Adafruit's RGB Matrix Bonnet installer).

Build:

    g++ -O3 -Iinclude falling-code.cpp -o falling-code -L$HOME/rpi-rgb-led-matrix/lib -lrgbmatrix -lrt -lm -lpthread

Install the program and the included systemd service, then start it now and at every boot:

    sudo install -m 755 falling-code /usr/local/bin/falling-code
    sudo cp falling-code.service /etc/systemd/system/
    sudo systemctl daemon-reload
    sudo systemctl enable --now falling-code.service

The included `falling-code.service` is set up for two 64x64 panels side by side (`--chained-matrix 2`). Edit its `ExecStart` line to match your panels and settings, then run `sudo systemctl daemon-reload && sudo systemctl restart falling-code.service`.

To update after changing the code, rebuild, then:

    sudo systemctl stop falling-code.service
    sudo install -m 755 falling-code /usr/local/bin/falling-code
    sudo systemctl start falling-code.service
