# acer-xv275k-p5-hdr-fix

Clears the gradient banding an Acer XV275K P5 shows after HDR turns on, by re-selecting its colour mode over DDC/CI from an Apple Silicon Mac.

Uses the private `IOAVService` API, so it is for personal use only.

## Requirements

- An Apple Silicon Mac, with the monitor connected over USB-C or DisplayPort. Tested on macOS 27.2 with an M5 Max over USB-C.
- An Acer XV275K P5. The fix does nothing on any other model.
- Apple's command line tools: `xcode-select --install`

## Install

    git clone https://github.com/ridafkih/acer-xv275k-p5-hdr-fix.git
    cd acer-xv275k-p5-hdr-fix
    make install

This builds the tool, copies it to `~/.local/bin`, and starts a launch agent that also starts at login. The agent runs the fix when it starts and each time the monitor's video link comes up, such as after a power cycle. The picture goes black for about two seconds while it runs. HDR has to be on in System Settings > Displays.

Check that it is working:

    tail ~/Library/Logs/acer-xv275k-p5-hdr-fix.log

Update:

    git pull
    make install

Uninstall:

    make uninstall

To build without installing, run `make`. The binary is `build/acer-xv275k-p5-hdr-fix`.

## Commands

    build/acer-xv275k-p5-hdr-fix get <code>
    build/acer-xv275k-p5-hdr-fix set <code> <value>
    build/acer-xv275k-p5-hdr-fix scan
    build/acer-xv275k-p5-hdr-fix watch
    build/acer-xv275k-p5-hdr-fix caps
    build/acer-xv275k-p5-hdr-fix fix
    build/acer-xv275k-p5-hdr-fix agent

Codes and values are hexadecimal VCP codes and values, such as `DC`. `watch` prints each control that changes. `fix` switches the colour mode (`E2`) away from HDR and back. Only `set` and `fix` write to the monitor.
