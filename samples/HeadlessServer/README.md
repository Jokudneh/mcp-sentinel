# Sample: headless server

Starts an `FEngineLoop` at 60 Hz with a `FChaosSolver` scene and one `FNetChannel` per client.

## Run

    GenerateProjectFiles.bat
    cmake --build out/win64 --config Development -j 32
    out\win64\Development\AthCoreTests.exe

## Constraints

- Tick budget 16666 us; hitches above 49998 us are logged once per frame.
- Packet payload limit is 1186 bytes (MTU 1200 minus the 14 byte wire header).
- Physics runs at a fixed 120 Hz with at most 8 substeps per frame.
