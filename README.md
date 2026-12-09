# Girls' Last Tour

Pebble Time 2 watch face.

![preview](preview.png)

## Dev

Needs Nix with flakes.

```sh
direnv allow
pebble sdk install 4.33.1
emu
```

Without direnv, use `nix develop --no-pure-eval` instead of `direnv allow`.

`emu` builds and opens the emulator. `build` only builds. `emu-kill` stops the emulator.

## Flash

In the Pebble phone app:

1. Settings > Phone > Connectivity: enable "Use LAN developer connection"
2. Devices > three dots on the watch: enable "Dev Connection"
3. Note the IPv4 address shown there

Then, with phone and computer on the same Wi-Fi:

```sh
flash <phone-ip>
```
