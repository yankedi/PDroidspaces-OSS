{
  version,
  lib,
  mkDroidspacesPackage,
  binSource,
  ...
}: {
  _module.args = {
    mkDroidspacesPackage = pkgs: hostPkgs:
      hostPkgs.stdenv.mkDerivation {
        pname = "droidspaces";
        inherit version;
        src = binSource;

        nativeBuildInputs = [pkgs.gnumake];

        enableParallelBuilding = true;

        # A musl CC is used as is by the native target, host and cross alike
        makeFlags = ["native"];

        installPhase = ''
          install -Dm755 output/droidspaces $out/bin/droidspaces
        '';

        meta.mainProgram = "droidspaces";
      };
  };

  perSystem = {pkgs, ...}: let
    muslTargets = {
      aarch64 = mkDroidspacesPackage pkgs pkgs.pkgsCross.aarch64-multiplatform-musl;
      x86_64 = mkDroidspacesPackage pkgs pkgs.pkgsCross.musl64;
      armhf = mkDroidspacesPackage pkgs pkgs.pkgsCross.muslpi;
      x86 = mkDroidspacesPackage pkgs pkgs.pkgsCross.musl32;
      riscv64 = mkDroidspacesPackage pkgs pkgs.pkgsCross.riscv64-musl;
    };

    mkMuslCross = pairs:
      pkgs.linkFarm "pdroidspaces-musl-cross" (lib.mapAttrsToList (triplet: cross: {
          name = "${triplet}-gcc";
          path = "${cross.stdenv.cc}/bin/${cross.stdenv.cc.targetPrefix}gcc";
        })
        pairs);

    muslCross = mkMuslCross {
      "aarch64-linux-musl" = pkgs.pkgsCross.aarch64-multiplatform-musl;
      "x86_64-linux-musl" = pkgs.pkgsCross.musl64;
    };

    muslCrossAll = mkMuslCross {
      "aarch64-linux-musl" = pkgs.pkgsCross.aarch64-multiplatform-musl;
      "x86_64-linux-musl" = pkgs.pkgsCross.musl64;
      "arm-linux-musleabihf" = pkgs.pkgsCross.muslpi;
      "i686-linux-musl" = pkgs.pkgsCross.musl32;
      "riscv64-linux-musl" = pkgs.pkgsCross.riscv64-musl;
    };

    commonDevInputs = [
      pkgs.gnumake
      pkgs.pkgsMusl.stdenv.cc
      pkgs.clang-tools
      pkgs.android-tools
      pkgs.python3
      pkgs.file
      pkgs.git
    ];

    mkDevShell = crossFarm: label:
      pkgs.mkShell {
        nativeBuildInputs = commonDevInputs;
        MUSL_CROSS = "${crossFarm}";

        shellHook = ''
          echo "PDroidspaces (${label}) devShell ready (MUSL_CROSS=$MUSL_CROSS)"
          echo "  make aarch64 | make native | make format | nix build .#aarch64"
        '';
      };
  in {
    _module.args.muslCrossAll = muslCrossAll;

    packages =
      muslTargets
      // {
        default = mkDroidspacesPackage pkgs pkgs.pkgsMusl;
        backend-all = pkgs.runCommand "pdroidspaces-backend-all-${version}" {} ''
          mkdir -p $out
          install -Dm755 ${muslTargets.x86_64}/bin/droidspaces $out/droidspaces-x86_64
          install -Dm755 ${muslTargets.aarch64}/bin/droidspaces $out/droidspaces-aarch64
          install -Dm755 ${muslTargets.armhf}/bin/droidspaces $out/droidspaces-armhf
          install -Dm755 ${muslTargets.x86}/bin/droidspaces $out/droidspaces-x86
          install -Dm755 ${muslTargets.riscv64}/bin/droidspaces $out/droidspaces-riscv64
        '';
      };

    legacyPackages.muslBuilds =
      muslTargets
      // {
        # Experimental
        ppc64 = lib.warn "ppc64 support is experimental" ((mkDroidspacesPackage pkgs pkgs.pkgsCross.ppc64-musl).overrideAttrs {
          NIX_CFLAGS_COMPILE = "-Wno-overflow";
        });
        ppc64le = lib.warn "ppc64le support is experimental" ((mkDroidspacesPackage pkgs pkgs.pkgsCross.musl-power).overrideAttrs {
          NIX_CFLAGS_COMPILE = "-Wno-overflow";
        });
      };

    devShells = {
      default = mkDevShell muslCross "aarch64+x86_64";
      cross-all = mkDevShell muslCrossAll "all-arches";
    };
  };
}
