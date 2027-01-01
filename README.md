# Sortarium

A sorting-algorithm visualiser with rainbow bar charts. Eight algorithms sort
the same shuffle step by step, with live comparison, swap and write counters.
Watch one at a time, all eight side by side, or race four against each other.
It can also render its own frames to PNG files for making videos, with no
screen capture.

![Race mode: Quick sort 1st, Merge sort 2nd, Insertion sort 3rd, Bubble sort still sorting](docs/race.png)

![All eight algorithms side by side](docs/all-eight.png)

## Download

**[Download Sortarium for Windows (zip)](https://github.com/glenwrhodes/Sortarium/releases/latest/download/Sortarium-windows-x64.zip)**
from the [latest release](https://github.com/glenwrhodes/Sortarium/releases/latest).

Unzip it anywhere and double-click `sortarium.exe`. There is no installer and
nothing else to install. Windows may warn that the app is from an unknown
publisher, because it isn't code-signed: choose **More info**, then **Run anyway**.

The zip holds two builds of the same program:

| File | Use it for |
| --- | --- |
| `sortarium.exe` | Double-clicking from Explorer: opens the window, no console |
| `sortarium.com` | Terminals: type `sortarium ...` in cmd or PowerShell inside the folder and Windows picks this one; it prints, waits, and returns an exit code |

## The eight algorithms

| Algorithm | What to watch for |
| --- | --- |
| Bubble sort | The largest values bubble to the right, one pass at a time |
| Cocktail shaker | Bubble passes in both directions: violet grows on the right, red on the left |
| Insertion sort | A sorted rainbow grows from the left; each new bar slides down into place |
| Selection sort | Scans for the smallest bar, then places it with a single swap |
| Shell sort | Rough order in big jumps first, then tidying with smaller gaps (the gap shows in the header) |
| Merge sort | Bottom-up: small sorted runs join into bigger ones. It writes from a spare array, so it counts writes instead of swaps |
| Quick sort | Splits around a pivot (marked by a triangle under its bar) into smaller and smaller pieces |
| Heap sort | Piles the array into a jagged heap, then peels the largest bar off to the right |

Compared bars flash white. Swapped bars flash bright with a glow. Written bars
get a white cap where the value landed.

## The window and its keys

`sortarium` with no options opens the window.

| Key | Does |
| --- | --- |
| Tab | Cycle views: Single, All Eight, Race |
| 1 to 8 | Show that algorithm on its own (in the order of the table above) |
| Space | Pause and resume |
| Right arrow | Step one operation while paused |
| + and - | Faster and slower (1, 2, 4, 8, 16, 24, 48, 96 or 192 operations a frame) |
| R | Reshuffle and start again |
| Esc | Quit |

- **Views:** Switching views or reshuffling starts every algorithm again on the same shuffle.
- **Race view:** Each algorithm gets a 1st, 2nd, 3rd or 4th badge as it finishes.
- **Fairness:** Every algorithm moves the same number of operations each frame, so the one that needs the fewest operations wins.

## Command line

```
sortarium [options]                  open the window and play live
sortarium --frames DIR [options]     render to DIR/frame_00000.png ... (no window)
sortarium --check                    start up, self-test, exit (no window)
```

| Option | Meaning |
| --- | --- |
| `--view single\|all\|race` | One algorithm (default), all eight in a grid, or a race of four |
| `--algo A` | The single view's algorithm: `bubble`, `cocktail`, `insertion`, `selection`, `shell`, `merge`, `quick` or `heap` (default `bubble`) |
| `--race A,B,C,D` | The race's four algorithms (default `bubble,insertion,merge,quick`); implies `--view race` |
| `--size WxH` | Frame or window size (default `1280x720`), e.g. `1920x1080` |
| `--speed K` | Operations per frame (default 24) |
| `--count N` | Stop after N frames (default: when everything is sorted, after a short hold) |
| `--seed S` | Shuffle seed (default 42); the same seed always gives the same shuffle |
| `--keys FILE` | Play timed key presses from a script (see below) |
| `--help` | List the options |

`--check` exits with code 0 when all is well. Bad options exit with code 2.

### Making a video

`--frames` draws into memory and saves every frame as a PNG. It never opens a
window or captures the screen:

```
sortarium --frames race --view race --size 1920x1080
```

At 60 frames a second, turn the frames into a video with, for example,
[ffmpeg](https://ffmpeg.org/):

```
ffmpeg -framerate 60 -i race/frame_%05d.png -c:v libx264 -pix_fmt yuv420p race.mp4
```

### Key scripts

`--keys FILE` presses keys at set frames, through the same code the keyboard
uses. With `--frames`, you can film the interactive views (switching, pausing,
stepping, reshuffling) exactly the same way every time. Each line is a frame
number and a key:

```
# examples/demo.keys
60   tab     # Single -> All Eight
200  tab     # All Eight -> Race
260  space   # pause
290  right   # step one operation
360  space   # run again
400  r       # reshuffle
460  plus    # faster
```

- **Keys:** `tab`, `space`, `right`, `plus` (or `+`), `minus` (or `-`), `r`, `1` to `8`, and `escape` (or `quit`).
- **Format:** Text after `#` is a comment. Frames must not go backwards, and several keys may share a frame.
- **Key log:** Each press is printed as it happens, to help when editing the video.
- **Status line:** In the window and in `--keys` runs, the footer shows the speed and a PAUSED sign.

```
sortarium --frames demo --keys examples/demo.keys --size 1920x1080
```

## Building from source

**You need:**
- Windows with Visual Studio 2022 (or newer) and its "Desktop development with C++" workload;
- CMake 3.20 or newer (Visual Studio includes one);
- an internet connection the first time, to download SDL2.

```
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
build\bin\Release\sortarium --check
```

**What the build does:**
- CMake downloads SDL2 2.30.9 and builds it statically into `build/`.
- The programs use the static C++ runtime, so they run without any extra DLLs.

**What the tests cover:**
- **Sorting logic:** every algorithm's recorded steps, when replayed, sort the input, with exact operation counts on known inputs.
- **Live controls:** the session behind the window and the key-script parser.
- **Drawing:** a self-check of the drawing.
- **The window loop:** run on SDL's invisible offscreen video driver, so the tests never open a window.

`scripts/package.ps1` builds the release zip, and `scripts/smoke-test.ps1`
runs it from a fresh folder. The GitHub Actions workflow in
`.github/workflows/release.yml` does the same on every push to `main`, then
publishes the zip as a release.

### How it works

- **Recording:** Each algorithm sorts a private copy of the array once and records every comparison, swap and write.
- **Playback:** The display replays that recording a few operations per frame. The counters, the highlights, the races and the PNG frames are all playback of the same recordings.
- **Repeatable:** The same seed always produces the same frames.

## Credits

Copyright © 2027 Tiny Moosh Games Inc.

Built with [SDL2](https://www.libsdl.org/) (zlib license),
[stb_image_write](https://github.com/nothings/stb) (public domain) and, for the
tests, [doctest](https://github.com/doctest/doctest) (MIT license).
