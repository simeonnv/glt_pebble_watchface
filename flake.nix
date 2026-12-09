{
  inputs = {
    nixpkgs.url = "github:cachix/devenv-nixpkgs/rolling";
    devenv.url = "github:cachix/devenv";
    devenv.inputs.nixpkgs.follows = "nixpkgs";
    pebble.url = "github:pebble-dev/pebble.nix";
  };

  nixConfig = {
    extra-trusted-public-keys = "devenv.cachix.org-1:w1cLUi8dv3hnoSPGAuibQv+f9TZLr6cv/Hm9XgU50cw= pebble.cachix.org-1:aTqwT2hR6lGggw/rPISRcHZctDv2iF7ewsVxf3Hq6ow=";
    extra-substituters = "https://devenv.cachix.org https://pebble.cachix.org";
  };

  outputs =
    {
      self,
      nixpkgs,
      devenv,
      pebble,
      ...
    }@inputs:
    let
      forEachSystem = nixpkgs.lib.genAttrs [
        "x86_64-linux"
        "x86_64-darwin"
        "aarch64-darwin"
      ];
    in
    {
      devShells = forEachSystem (
        system:
        let
          pkgs = nixpkgs.legacyPackages.${system};
          pebblePkgs = pebble.packages.${system};
          platform = "emery";
          mirrorUrl = "git@github.com:simeonnv/glt_pebble_watchface.git";
        in
        {
          default = devenv.lib.mkShell {
            inherit inputs pkgs;
            modules = [
              {
                stdenv = pkgs.stdenvNoCC;

                packages = [
                  pkgs.nodejs
                  pebblePkgs.pebble-tool
                  pebblePkgs.pebble-qemu
                  pebblePkgs.pebble-toolchain-bin
                ];

                env.PEBBLE_EXTRA_PATH = pkgs.lib.makeBinPath [
                  pebblePkgs.pebble-qemu
                  pebblePkgs.pebble-toolchain-bin
                ];

                scripts = {
                  build = {
                    description = "Build the watch face into build/*.pbw";
                    exec = ''
                      cd "$DEVENV_ROOT"
                      pebble build "$@"
                    '';
                  };

                  emu = {
                    description = "Build and run in the emulator: emu [platform] (default ${platform})";
                    exec = ''
                      set -e
                      cd "$DEVENV_ROOT"
                      pebble build
                      pebble install --emulator "''${1:-${platform}}"
                    '';
                  };

                  emu-headless = {
                    description = "Build and run in the emulator without a window (VNC): emu-headless [platform]";
                    exec = ''
                      set -e
                      cd "$DEVENV_ROOT"
                      pebble build
                      pebble install --emulator "''${1:-${platform}}" --vnc
                    '';
                  };

                  emu-kill = {
                    description = "Stop the emulator";
                    exec = ''
                      pebble kill "$@"
                    '';
                  };

                  logs = {
                    description = "Follow app logs from the emulator: logs [platform]";
                    exec = ''
                      cd "$DEVENV_ROOT"
                      pebble logs --emulator "''${1:-${platform}}"
                    '';
                  };

                  shot = {
                    description = "Screenshot the emulator: shot [file] [platform]";
                    exec = ''
                      cd "$DEVENV_ROOT"
                      pebble screenshot --no-open --emulator "''${2:-${platform}}" "''${1:-screenshot.png}"
                    '';
                  };

                  flash = {
                    description = "Build and install on the real watch over LAN: flash [phone-ip]";
                    exec = ''
                      set -e
                      cd "$DEVENV_ROOT"
                      if [ -f .env ]; then
                        . ./.env
                      fi
                      ip="''${1:-''${PEBBLE_PHONE_IP:-}}"
                      if [ -z "$ip" ]; then
                        echo "No phone IP. Run: flash <phone-ip>, or put PEBBLE_PHONE_IP=<phone-ip> in .env" >&2
                        exit 1
                      fi
                      pebble build
                      pebble install --phone "$ip"
                    '';
                  };

                  watch-logs = {
                    description = "Follow app logs from the real watch: watch-logs [phone-ip]";
                    exec = ''
                      cd "$DEVENV_ROOT"
                      if [ -f .env ]; then
                        . ./.env
                      fi
                      ip="''${1:-''${PEBBLE_PHONE_IP:-}}"
                      if [ -z "$ip" ]; then
                        echo "No phone IP. Run: watch-logs <phone-ip>, or put PEBBLE_PHONE_IP=<phone-ip> in .env" >&2
                        exit 1
                      fi
                      pebble logs --phone "$ip"
                    '';
                  };

                  mirror = {
                    description = "Push the current branch to origin and the GitHub mirror";
                    exec = ''
                      set -e
                      cd "$DEVENV_ROOT"
                      branch="$(git rev-parse --abbrev-ref HEAD)"
                      git push origin "$branch"
                      git push ${mirrorUrl} "$branch"
                    '';
                  };
                };

                enterShell = ''
                  echo "Girls' Last Tour watch face: build | emu | emu-headless | emu-kill | logs | shot | flash | watch-logs | mirror"
                '';
              }
            ];
          };
        }
      );
    };
}
