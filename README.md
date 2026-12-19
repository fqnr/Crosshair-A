# Crosshair A

A crosshair editor for Windows. Put a crosshair together from basic shapes or draw it pixel by pixel, and it sits in the middle of your screen on top of your game.

![Screenshot](docs/screenshot.png)

It's a single exe. No installer, no account.

## Usage

1. Start `Crosshair.exe`. The first time you run it, you get five crosshairs to play around with.
2. Pick one on the left, or hit **+** to make a new one.
3. Change the settings on the right. The preview shows the exact pixels that end up on your screen.
4. Set your game to **borderless windowed** or windowed mode.

You can minimize the window and the crosshair stays. Close the program and it's gone.

**F8** shows and hides the crosshair. To use a different key, click the F8 button and press the new one. Combinations like Ctrl+F2 work too. If the key shows up in red, another program is already using it.

## Settings

### Shapes

- Inner and outer lines, each with length, thickness and gap
- Every side can be switched off on its own. Turn off the top one and you have a T crosshair.
- Center dot, square or round, with its own color if you want
- Circle with radius and thickness
- Outline, so you can still see the crosshair on bright backgrounds
- Color, opacity and rotation

### Draw

A 31 x 31 pixel grid. Left mouse button draws, right one erases. Everything is mirrored in both directions by default, so you only have to draw a quarter of it. You can turn that off.

**From shapes** copies whatever you set up under "Shapes" into the grid as pixels. Anything that doesn't fit gets cut off. If the result is too small in game, raise the size under "Image". **Clear** empties the grid.

### Everything else

- **Position** moves the crosshair, in case the center of your game isn't the center of your monitor.
- **Hide while holding right mouse button** does what it says. Made for games that have their own sight when you aim.
- **Monitor** picks the screen the crosshair shows up on.
- The colored dots above the preview only change the preview background.
- Scroll over the preview to zoom.
- Double-click the number next to a slider to type in a value.
- Ctrl+Z undoes changes until you switch to another crosshair. It doesn't bring back deleted ones.

Light or dark mode follows your Windows setting.

## Sharing crosshairs

Every crosshair is a text file in the `crosshairs` folder next to the exe, and the file name is the name you see in the list. To share one, just send the file. The other person drops it into their own `crosshairs` folder and restarts the program.

Everything else is stored in `settings.ini`. Since it all gets saved next to the exe, don't put it in `C:\Program Files`, because the program can't write there.

## Building it yourself

You need 64-bit Windows 10 or 11 and the [Visual Studio Build Tools](https://visualstudio.microsoft.com/downloads/) with "Desktop development with C++". A regular Visual Studio install with C++ works as well.

Then double-click `build.bat`. It finds the compiler on its own and puts the result in `dist\Crosshair.exe`.

Close the program before you build. Windows won't let the exe be replaced while it's running, so the build stops.

If you call the script from another script, add `nopause` so it doesn't wait for a key at the end:

```bat
build.bat nopause
```

ImGui 1.92.9 is included in `src\imgui`, so there's nothing else to download.

### Source files

| File | What's in it |
| --- | --- |
| `src/main.cpp` | window, Direct3D 11, main loop, hotkey |
| `src/ui.cpp` | the whole interface |
| `src/app.cpp` | crosshair list, settings, undo |
| `src/crosshair.cpp` | draws the crosshair, loads and saves the files |
| `src/overlay.cpp` | the transparent window on top of the game |

## Problems

**I can't see anything in game.**
Most of the time the game is running in exclusive fullscreen. Switch it to borderless windowed. If that's not it, check that "Show crosshair" is on and the right monitor is selected.

**The crosshair disappears when I right-click.**
"Hide while holding right mouse button" is turned on.

**It's not quite in the center.**
The crosshair uses the center of the monitor, not the center of the game window. Play borderless or adjust the position.

**Can I get banned for this?**
All the program does is put a window on top of your screen. It doesn't read game memory or change any game files. Some games don't allow overlays at all though, so check the rules first. I can't promise you anything.

## Credits

[Dear ImGui](https://github.com/ocornut/imgui) by Omar Cornut, MIT license. The license text is in `src/imgui/LICENSE.txt`.
