<!--
title: Nix/NixOS
section: Reference
order: 3
desc: Build PDroidspaces static binaries with Nix Flakes and run NixOS in a container: build a tarball, import the compatibility module, and try the experimental Finix system.
keywords: nixos, droidspaces, pdroidspaces, nix, flake, container, android, finix, containerized
-->

# Nix and NixOS

## Build PDroidspaces binaries with Nix Flakes

You can build static musl PDroidspaces binaries or enter the cross-compilation devShell straight from this repository's flake:

```sh
nix build github:yankedi/PDroidspaces-OSS#aarch64
nix build github:yankedi/PDroidspaces-OSS#default
nix develop github:yankedi/PDroidspaces-OSS
```

Supported binary packages: `default` (native musl), `aarch64`, `x86_64`, `armhf`, `x86`, and `riscv64`.

## Build a NixOS tarball

The repository's flake builds a minimal NixOS rootfs for PDroidspaces / Droidspaces:

```sh
nix build github:yankedi/PDroidspaces-OSS#nixosDroidspacesTarballs.aarch64-linux.minimal
```

On a kernel of 5.4 or older, build the variant pinned to systemd 259 instead. systemd 260 dropped support for those kernels.

```sh
nix build github:yankedi/PDroidspaces-OSS#nixosDroidspacesTarballs.aarch64-linux.minimal-with-systemd-v259
```

Install the result with **Install from file** in the app, or point `--rootfs` at the extracted directory on Linux. Once it boots, configure it.

## Configure NixOS for PDroidspaces

Import the `working-droidspaces-rootfs-minimal` module into your system:

```nix
# flake.nix
droidspaces.url = "github:yankedi/PDroidspaces-OSS";

# configuration
{inputs, ...}: {
  imports = [inputs.droidspaces.nixosModules.working-droidspaces-rootfs-minimal];
}
```

On a kernel of 5.4 or older, pin nixpkgs to a release whose systemd still supports it:

```nix
nixpkgs-with-systemd-v259.url = "github:NixOS/nixpkgs/b86751bc4085f48661017fa226dee99fab6c651b";
```

The module can also build your own configuration as a PDroidspaces / Droidspaces tarball:

```sh
nix build .#<hostname>.config.system.build.tarball
```

## Without systemd

Set the container's custom init to `/bin/sh`. You can enter the container and use it as a shell environment, and no services run.

## Finix (experimental)

Finix is an experimental NixOS-like system that uses finit as its init instead of systemd:

```sh
nix build github:yankedi/PDroidspaces-OSS#finixDroidspacesTarballs.aarch64-linux.experimental
```

---

Previous: [Community-supported devices](community-supported-devices.md) | Next: [Uninstallation](Uninstallation.md)
