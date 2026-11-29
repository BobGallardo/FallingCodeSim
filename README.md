# FallingCodeSim

A simulation of Matrix-style falling code for HUB75 RGB LED panels driven by a Raspberry Pi.

[![View the example here](https://img.youtube.com/vi/EgAk3i24URg/0.jpg)](https://www.youtube.com/watch?v=EgAk3i24URg)

Green streams with fading trails fall across your panels at different speeds and lengths. It works with one panel or many, in any arrangement, and every part of the animation, including its color, can be tuned from the command line. An optional web page shows a live copy of the panels, where you can try other colors before changing the display.

> **Want plane spotting too?** [falling-code-flight-tracker-matrix](https://github.com/BobGallardo/falling-code-flight-tracker-matrix) runs this same animation and switches to flight details when a plane passes overhead, using an ADS-B feed on your network.

## Contents

- [How it works](#how-it-works)
- [Requirements](#requirements)
- [Quick start](#quick-start)
- [Options](#options)
- [Panel layouts](#panel-layouts)
- [Examples](#examples)
- [Live preview in a browser](#live-preview-in-a-browser)
- [Run at boot with systemd](#run-at-boot-with-systemd)
- [Everyday commands](#everyday-commands)
- [Updating](#updating)
- [Troubleshooting](#troubleshooting)
- [Project layout](#project-layout)
- [Credits and license](#credits-and-license)

## How it works

- The program creates `--max-chars` falling characters, each starting at a random column above the top of the display.
- Each character is drawn as a bright head with a trail that fades out behind it, in `--rain-color` (green by default). Its trail length is `--tail-length`, varied by up to `--tail-length-variance` percent.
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
- `g++` and `make` (`sudo apt install build-essential`)
- No other libraries: the preview web server is built in.

## Quick start

```bash
git clone https://github.com/BobGallardo/FallingCodeSim.git
cd FallingCodeSim
make

# One 64x64 panel
sudo ./falling-code

# Two 64x64 panels side by side
sudo ./falling-code --chained-matrix 2
```

Press Ctrl+C to stop. It must run with `sudo` to access the panels. If another program, such as a boot service, is already driving the panels, stop it first (see [Everyday commands](#everyday-commands)).

If the library is somewhere other than `~/rpi-rgb-led-matrix`, build with `make RGB_LIB_DISTRIBUTION=/path/to/rpi-rgb-led-matrix`.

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
| `--rain-color [hex]` | 00ff00 | Color of the falling code, as 6 hex digits `RRGGBB` (a leading `#` is fine). The trail fades from this color to black. |

**Preview**

| Option | Default | Description |
| --- | --- | --- |
| `--web-ssh-command [text]` | generic | Login command the preview page shows in its steps for applying the color (see [Live preview](#live-preview-in-a-browser)) |
| `--web-port [port]` | 0 | Serve a live copy of the display on this port (see [Live preview](#live-preview-in-a-browser)); 0 turns it off |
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

Blue-cyan rain instead of green:

```bash
sudo ./falling-code --chained-matrix 2 --rain-color 00c8ff
```

With the live preview page on port 8080:

```bash
sudo ./falling-code --chained-matrix 2 --web-port 8080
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

## Live preview in a browser

Add `--web-port 8080` and the program serves a live copy of the panels at `http://<pi-address>:8080/`. Open it on any phone or computer on the same network. The page draws every pixel as a round LED, refreshes about 20 times a second, and shows whether it is connected.

The program keeps a copy of each frame as it draws it, so the page shows exactly what goes to the panels, at their full resolution. A screen shows colors a little differently from LEDs, so judge final colors on the panels.

**Trying colors.** Under the preview there's a color picker and a hex box for the rain color. Picking a color changes only the preview in your browser, never the panels. The preview gets a yellow border while it shows your draft color.

- **Display's colors** goes back to the color the panels use now. **Built-in defaults** goes back to the original green.
- **Show command-line options** shows the two steps to put the color in the picker on the panels: the command to log in to the Pi, then one command to run there, with a Copy button, for example `sudo falling-code-colors --reset --rain-color 00c8ff`.

**Applying colors with `falling-code-colors`.** `sudo make install` also installs this script. It changes only the color options on the `ExecStart` line of `/etc/systemd/system/falling-code.service`, keeps a copy of the old file as `falling-code.service.colors-bak`, reloads systemd, and restarts the service if it's running.

```bash
# Change just the color
sudo falling-code-colors --rain-color 00c8ff
# The same; --reset clears the old color first
sudo falling-code-colors --reset --rain-color 00c8ff
# Back to the built-in color
sudo falling-code-colors --reset
# Print the color options in use
falling-code-colors --show
```

**Login command on the page.** The steps show `ssh <your-user>@<address>` by default. Pass `--web-ssh-command` to show your own, for example `--web-ssh-command "ssh -i ~/.ssh/id_ed25519 pi@mypi.local"`. Keep a personal login in the installed service file only, not in a public repo. In a systemd `ExecStart` line, write `$` as `$$` and `\` as `\\`, or systemd changes them before the program sees them.

**For your own viewer.** The server only answers GET requests:

- `GET /frame`: the latest frame as raw bytes. Width and height as 2-byte little-endian numbers, then one R, G, B byte per pixel, row by row.
- `GET /layers`: the same frame in a form you can recolor. Width and height, then the rain color it was drawn with (3 bytes), then 2 bytes per pixel: 1 for rain or 0 for off, and its brightness (0-255). A pixel's color is `color * brightness / 255`.
- `GET /settings`: the color in use and the built-in default, as JSON.

**Security.** Nothing on the page can change the panels, so there's no login. Anyone who can reach the port can watch, so keep it on your home network and don't forward the port on your router. Pick a port that nothing else uses; port 80 is often taken by another web server, such as lighttpd.

The [flight tracker](https://github.com/BobGallardo/falling-code-flight-tracker-matrix) has the same preview page, with colors for its plane screen too. `preview.h`, `web.h` and `web.cpp` are the same files in both repos, and `falling-code-colors` matches the tracker's `falling-code-tracker-colors` apart from its service name and color list.

## Run at boot with systemd

The included `falling-code.service` starts the animation at boot and restarts it if it stops. It's set up for two 64×64 panels side by side (`--chained-matrix 2`), with the preview page on port 8080 (`--web-port 8080`).

1. Build and install the program:

   ```bash
   make
   sudo make install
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

Change the color (pick it on the [preview page](#live-preview-in-a-browser) first if you like):

```bash
sudo falling-code-colors --rain-color 00c8ff
```

Change other settings:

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
make
sudo systemctl stop falling-code.service
sudo make install
sudo systemctl start falling-code.service
```

This only replaces the program and the `falling-code-colors` script. Your installed service file and its settings are left alone.

## Troubleshooting

| Problem | What to check |
| --- | --- |
| `Could not initialize matrix` | Run with `sudo`, and make sure no other program or service is driving the panels. |
| `led-matrix-c.h: No such file or directory` when building | Run `make` from the repo folder so it finds the header. |
| `led-matrix.h` or `canvas.h: No such file or directory` when building | `make` looks for the library's headers in `~/rpi-rgb-led-matrix/include`. Pass `RGB_LIB_DISTRIBUTION=/path/to/rpi-rgb-led-matrix` if it's elsewhere. |
| `cannot find -lrgbmatrix` when building | Build the rpi-rgb-led-matrix library first, or pass `RGB_LIB_DISTRIBUTION` to `make`. |
| Preview page doesn't load | Check that `--web-port` is set and the port is free (`sudo ss -ltnp`). The log shows `Preview page at ...` when it starts. |
| Only one panel lights up, or the animation is squashed | Check `--width`, `--height`, `--chained-matrix` and `--parallel` against your panels. |
| Panels are arranged wrong (pieces swapped or upside down) | Use `--led-pixel-mapper`, e.g. `"U-mapper"` or `"Rotate:180"`. |
| Flicker or noise on the panels | Try `--led-slowdown-gpio=2` (or higher) and see the [rpi-rgb-led-matrix troubleshooting guide](https://github.com/hzeller/rpi-rgb-led-matrix#troubleshooting). |
| `Unknown option or missing value for: ...` | Check the option's spelling, and that it's followed by a value. |

## Project layout

```
falling-code.cpp         The program
colors.h                 The rain color option
preview.h                Keeps a copy of each frame for the preview page
web.cpp, web.h           Built-in web server for the preview page
falling-code_cpp.cpp     An earlier version of the program, kept for reference
falling-code.service     systemd service (edit before installing if needed)
Makefile                 make, sudo make install, make clean
falling-code-colors      Sets the color in the installed service (installed by make install)
include/led-matrix-c.h   rpi-rgb-led-matrix C API header
```

## Credits and license

- LED panel driver: [rpi-rgb-led-matrix](https://github.com/hzeller/rpi-rgb-led-matrix) by Henner Zeller. This repo includes its `led-matrix-c.h` header.

Licensed under the GNU General Public License v3.0. See [LICENSE](LICENSE).
