# unband

Clears the gradient banding an Acer XV275K P5 shows after HDR turns on, by re-selecting its colour mode over DDC/CI from an Apple Silicon Mac.

Uses the private `IOAVService` API, so it is for personal use only.

## Build

    make

## Run automatically

    make install
    make uninstall

`make install` starts a launch agent that runs the fix when the monitor connects or HDR turns on. It logs to `~/Library/Logs/unband.log`.

## Commands

    build/unband get <code>
    build/unband set <code> <value>
    build/unband scan
    build/unband watch
    build/unband caps
    build/unband fix
    build/unband agent

Codes and values are hexadecimal VCP codes and values, such as `DC`. `watch` prints each control that changes. `fix` switches the colour mode (`E2`) away from HDR and back. Only `set` and `fix` write to the monitor.
