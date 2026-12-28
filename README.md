# unband

Clears the gradient banding an Acer XV275K P5 shows after HDR turns on, by re-selecting its colour mode over DDC/CI from an Apple Silicon Mac.

Uses the private `IOAVService` API, so it is for personal use only.

## Build

    make

## Commands

    build/unband get <code>
    build/unband scan
    build/unband caps

Codes are hexadecimal VCP codes, such as `DC`. All three commands only read from the monitor.
