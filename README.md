# FallingCodeSim

A simulation of Matrix-style falling code for HUB75 RGB LED panels driven by a Raspberry Pi.

[![View the example here](https://img.youtube.com/vi/EgAk3i24URg/0.jpg)](https://www.youtube.com/watch?v=EgAk3i24URg)

Green streams with fading trails fall across your panels at different speeds and lengths. It works with one panel or many, in any arrangement, and every part of the animation can be tuned from the command line.

> **Want plane spotting too?** [falling-code-flight-tracker-matrix](https://github.com/BobGallardo/falling-code-flight-tracker-matrix) runs this same animation and switches to flight details when a plane passes overhead, using an ADS-B feed on your network.

## Contents

- [How it works](#how-it-works)
- [Requirements](#requirements)
- [Quick start](#quick-start)
- [Options](#options)
- [Panel layouts](#panel-layouts)
- [Examples](#examples)
- [Run at boot with systemd](#run-at-boot-with-systemd)
- [Everyday commands](#everyday-commands)
- [Updating](#updating)
- [Troubleshooting](#troubleshooting)
- [Project layout](#project-layout)
- [Credits and license](#credits-and-license)

## How it works

- The program creates `--max-chars` falling characters, each starting at a random column above the top of the display.
- Each character is drawn as a bright green head with a trail that fades out behind it. Its trail length is `--tail-length`, varied by up to `--tail-length-variance` percent.
- Each character falls at `--speed` pixels per frame, varied by up to `--speed-variance` percent for the share of characters set by `--speed-effect`.
- When a character's trail has fallen off the bottom, it starts again at the top in a new random column.
- The display updates about 20 times a second and fills every panel, however many you connect.

## Requirements

**Hardware**

- Raspberry Pi
- [Adafruit RGB Matrix Bonnet](https://www.adafruit.com/product/3211) (or HAT) for Raspberry Pi
- One or more HUB75 RGB LED panels, e.g. 64×64 ([example devices](https://www.aliexpress.com/item/3256805021298783.html))

**Software**

- The [rpi-rgb-led-matrix](https://github.com/hzeller/rpi-rgb-led-matrix) library built in `~/rpi-rgb-led-matrix`. Adafruit's RGB Matrix Bonnet installer sets this up.
- `g++` (`sudo apt install build-essential`)

## Quick start

```bash
git clone https://github.com/BobGallardo/FallingCodeSim.git
cd FallingCodeSim
g++ -O3 -Iinclude falling-code.cpp -o falling-code -L$HOME/rpi-rgb-led-matrix/lib -lrgbmatrix -lrt -lm -lpthread

# One 64x64 panel
sudo ./falling-code

# Two 64x64 panels side by side
sudo ./falling-code --chained-matrix 2
```

Press Ctrl+C to stop. It must run with `sudo` to access the panels. If another program, such as a boot service, is already driving the panels, stop it first (see [Everyday commands](#everyday-commands)).

If the library is somewhere other than `~/rpi-rgb-led-matrix`, change the `-L` path in the build command.

## Options

Run `./falling-code --help` for the same list.

**Display**

| Option | Default | Description |
| --- | --- | --- |
| `--width [value]` | 64 | Width of one LED panel in pixels |
| `--height [value]` | 64 | Height of one LED panel in pixels |
| `--chained-matrix [value]` | 1 | Number of chained panels |
| `--parallel [value]` | 1 | Number of parallel chains (1-3) |
| `--led-*` | | Any rpi-rgb-led-matrix [option](https://github.com/hzeller/rpi-rgb-led-matrix#changing-parameters-via-command-line-flags), passed straight to the library, e.g. `--led-pixel-mapper="U-mapper"`, `--led-brightness=60`, `--led-slowdown-gpio=2` |

**Animation**

| Option | Default | Description |
| --- | --- | --- |
| `--max-chars [value]` | 100 | Number of falling characters (1-1000). More characters make a denser rain. |
| `--speed [value]` | 3 | Base fall speed in pixels per frame (1-100) |
| `--speed-variance [value]` | 25 | How much speeds vary, in percent (0-100). At 25, speeds range from 75% to 125% of `--speed`. |
| `--speed-effect [value]` | 100 | Percent of characters whose speed varies (0-100). The rest fall at exactly `--speed`. |
| `--tail-length [value]` | 25 | Trail length in pixels (1-50) |
| `--tail-length-variance [value]` | 25 | How much trail lengths vary, in percent (0-100) |
| `--tail-length-effect [value]` | 100 | Percent of characters whose trail length varies (0-100) |
| `--help` | | Show the options and exit |

## Panel layouts

The animation fills the whole display. `--width` and `--height` describe **one** panel, and `--chained-matrix` and `--parallel` say how many there are. Because the defaults are 64×64, panels of that size only need the count:

| Setup | Options |
| --- | --- |
| One 64×64 panel | *(none)* |
| Two 64×64 panels side by side | `--chained-matrix 2` |
| Three 64×64 panels in a row | `--chained-matrix 3` |
| Four 64×64 panels in a 2×2 square, one chain | `--chained-matrix 4 --led-pixel-mapper="U-mapper"` |
| Two chains of two panels, stacked (needs a board with more than one chain output; the Adafruit Bonnet has one) | `--chained-matrix 2 --parallel 2` |
| One 64×32 panel | `--height 32` |
| Two 64×64 panels stacked vertically | `--chained-matrix 2 --led-pixel-mapper="Rotate:90"` (turn the panels to match) |

The `--led-pixel-mapper` option comes from the rpi-rgb-led-matrix library and accepts a semicolon-separated list, e.g. `"U-mapper;Rotate:90"`. See its [pixel mapper documentation](https://github.com/hzeller/rpi-rgb-led-matrix#changing-parameters-via-command-line-flags).

## Examples

Fast, short streams:

```bash
sudo ./falling-code --chained-matrix 2 --speed 20 --tail-length 15 --speed-variance 30
```

Half the characters at a steady speed, most with varied trails:

```bash
sudo ./falling-code --chained-matrix 2 --max-chars 100 --speed-effect 50 --tail-length-effect 75
```

Dense, slow rain with long trails that vary a lot (the settings used on the original two-panel build):

```bash
sudo ./falling-code --chained-matrix 2 --max-chars 150 --speed 3 --speed-variance 50 --speed-effect 100 \
  --tail-length 25 --tail-length-variance 80 --tail-length-effect 100
```

Sparse, calm rain for a dark room, at half brightness:

```bash
sudo ./falling-code --chained-matrix 2 --max-chars 40 --speed 1 --tail-length 40 --led-brightness=50
```

Four panels in a 2×2 square:

```bash
sudo ./falling-code --chained-matrix 4 --led-pixel-mapper="U-mapper"
```

Every option spelled out, so you can copy and adjust it:

```bash
sudo ./falling-code --width 64 --height 64 --chained-matrix 2 --max-chars 100 --speed 3 --speed-variance 25 \
  --speed-effect 100 --tail-length 25 --tail-length-variance 25 --tail-length-effect 100
```

## Run at boot with systemd

The included `falling-code.service` starts the animation at boot and restarts it if it stops. It's set up for two 64×64 panels side by side (`--chained-matrix 2`).

1. Build and install the program:

   ```bash
   g++ -O3 -Iinclude falling-code.cpp -o falling-code -L$HOME/rpi-rgb-led-matrix/lib -lrgbmatrix -lrt -lm -lpthread
   sudo install -m 755 falling-code /usr/local/bin/falling-code
   ```

2. If needed, edit the `ExecStart` line in `falling-code.service` to match your panels and settings.

3. Install and start the service:

   ```bash
   sudo cp falling-code.service /etc/systemd/system/
   sudo systemctl daemon-reload
   sudo systemctl enable --now falling-code.service
   ```

Only one program can drive the panels at a time. If you use the [flight tracker](https://github.com/BobGallardo/falling-code-flight-tracker-matrix), run its service or this one, not both.

## Everyday commands

Status and logs:

```bash
systemctl status falling-code.service
journalctl -u falling-code.service -f        # follow the log live (Ctrl+C to stop)
```

Start, stop and restart:

```bash
sudo systemctl restart falling-code.service
sudo systemctl stop falling-code.service     # panels go dark until started again
sudo systemctl start falling-code.service
```

Change settings:

```bash
sudo nano /etc/systemd/system/falling-code.service   # edit the ExecStart line
sudo systemctl daemon-reload
sudo systemctl restart falling-code.service
```

Turn starting at boot on or off:

```bash
sudo systemctl enable falling-code.service
sudo systemctl disable falling-code.service
```

Try new settings by hand while the service is installed:

```bash
sudo systemctl stop falling-code.service
sudo ./falling-code --chained-matrix 2 --speed 5 --tail-length 30
sudo systemctl start falling-code.service
```

Switch between this and the flight tracker:

```bash
sudo systemctl disable --now falling-code-tracker.service && sudo systemctl enable --now falling-code.service   # falling code only
sudo systemctl disable --now falling-code.service && sudo systemctl enable --now falling-code-tracker.service   # flight tracker
```

## Updating

After pulling or changing the code:

```bash
cd ~/FallingCodeSim
git pull
g++ -O3 -Iinclude falling-code.cpp -o falling-code -L$HOME/rpi-rgb-led-matrix/lib -lrgbmatrix -lrt -lm -lpthread
sudo systemctl stop falling-code.service
sudo install -m 755 falling-code /usr/local/bin/falling-code
sudo systemctl start falling-code.service
```

This only replaces the program. Your installed service file and its settings are left alone.

## Troubleshooting

| Problem | What to check |
| --- | --- |
| `Could not initialize matrix` | Run with `sudo`, and make sure no other program or service is driving the panels. |
| `led-matrix-c.h: No such file or directory` when building | Build from the repo folder so `-Iinclude` finds the header. |
| `cannot find -lrgbmatrix` when building | Build the rpi-rgb-led-matrix library first, and point `-L` at its `lib` folder. |
| Only one panel lights up, or the animation is squashed | Check `--width`, `--height`, `--chained-matrix` and `--parallel` against your panels. |
| Panels are arranged wrong (pieces swapped or upside down) | Use `--led-pixel-mapper`, e.g. `"U-mapper"` or `"Rotate:180"`. |
| Flicker or noise on the panels | Try `--led-slowdown-gpio=2` (or higher) and see the [rpi-rgb-led-matrix troubleshooting guide](https://github.com/hzeller/rpi-rgb-led-matrix#troubleshooting). |
| `Unknown option or missing value for: ...` | Check the option's spelling, and that it's followed by a value. |

## Project layout

```
falling-code.cpp         The program
falling-code_cpp.cpp     An earlier version of the program, kept for reference
falling-code.service     systemd service (edit before installing if needed)
include/led-matrix-c.h   rpi-rgb-led-matrix C API header
```

## Credits and license

- LED panel driver: [rpi-rgb-led-matrix](https://github.com/hzeller/rpi-rgb-led-matrix) by Henner Zeller. This repo includes its `led-matrix-c.h` header.

Licensed under the GNU General Public License v3.0. See [LICENSE](LICENSE).
