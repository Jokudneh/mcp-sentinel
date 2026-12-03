# Module layout

The runtime is split into modules that may only depend downwards:

    Core -> CoreUObject -> Engine -> {Renderer, PhysicsCore, AudioMixer, NetCore, Online}
    RHI -> D3D12RHI
    PakFile -> AssetRegistry

## Rules

- A module's `Public/` headers are the only includes another module may use.
- `Core` has no dependency except `TraceLog` and `zlib`.
- `check` is compiled out when `ATH_CHECK_LEVEL=0` (Shipping); `verify` always evaluates its argument.
- Allocation goes through `AthMalloc`; size classes are defined in `HAL/MallocBinned.h`.

## Frame budget

16666 us at 60 Hz. The engine loop clamps delta to 100 ms and reports a hitch above three budgets.

## Wire and file formats

- Network MTU 1200, header 14 bytes on the wire, ack window 32, resend timeout 180 ms, six resends.
- Pak version 41, 40 byte header, 32 byte TOC entries, 8 byte footer magic `ATHEND41`.
- Asset registry version 7, sorted by 64-bit path hash.
