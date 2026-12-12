# Niklas PhD hat

Firmware and phone page for a XIAO ESP32S3 that runs a WiFi access point, a WS2812B LED ring and a hook for the FOC drive.
Design and plan: `docs/claude/`.

## Build and test

    python -m pip install -U platformio
    pio test -e native          # host tests (needs gcc)
    pio run -e xiao             # firmware
    pio run -e xiao -t upload --upload-port COM6
    pio run -e xiao -t uploadfs --upload-port COM6   # phone page from data/
    pio device monitor -p COM6

On Windows with a space in the user name set `PLATFORMIO_CORE_DIR=D:\.platformio`.
