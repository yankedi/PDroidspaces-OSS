English | [简体中文](./Documentation/zh-CN/README.md)

<img src="Documentation/resources/readme/hero.png" alt="Real Linux on Android, systemd and all. PDroidspaces runs full Linux distributions directly on your phone's own kernel." width="100%">

[![Latest release](https://img.shields.io/github/v/release/yankedi/PDroidspaces-OSS?label=Release&style=for-the-badge)](https://github.com/yankedi/PDroidspaces-OSS/releases/latest)
[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg?style=for-the-badge)](./LICENSE)
[![Upstream](https://img.shields.io/badge/Upstream-Droidspaces--OSS-1F6FEB?style=for-the-badge&logo=github)](https://github.com/ravindu644/Droidspaces-OSS)

# PDroidspaces

**PDroidspaces** (`P` = Privacy) is a low-intrusion, privacy-focused fork of [Droidspaces-OSS](https://github.com/ravindu644/Droidspaces-OSS) by [ravindu644](https://github.com/ravindu644) and contributors.

PDroidspaces runs full Linux distributions as containers on a rooted Android phone or a Linux PC. Each container boots its own init system, whether systemd, OpenRC or any other, on the host's kernel. This fork focuses on **keeping intrusion into the host Android system to a minimum**, scoping runtime PTYs, IPC sockets, and image mounts privately instead of polluting host-global namespaces. It stays drop-in compatible with upstream containers, configuration files, SELinux policy (`droidspacesd`), `/data/local/Droidspaces` workspaces, and CLI commands (`droidspaces`).

**There is no emulation and no virtual machine**, so programs run at native speed. One static binary under 400 KB does all of it, and the Android app drives that binary so you never need a terminal to get started.

## Minimal Host Intrusion (Fork Additions)

PDroidspaces is designed to leave the host Android system as clean and untouched as possible. Compared to upstream Droidspaces-OSS, it adds three isolation changes that keep container runtime state out of host-global namespaces:

1. **Detached `devpts` session PTYs (`fsopen`/`fsconfig`/`fsmount` + `TIOCGPTPEER`)**: Allocates container session PTYs on a private detached `devpts` superblock instead of the host `/dev/pts`, keeping container session PTY nodes out of the host Android `/dev/pts` table.
2. **Private filesystem Unix sockets (`<workspace>/Sock/`)**: Replaces global `@droidspaces*` abstract Unix sockets with filesystem sockets under `<workspace>/Sock/daemon.sock` and `<workspace>/Sock/cmd/<safe>.cmd` (`0700`/`0600` on Android, `0750`/`0660 root:droidspaces` on Linux), keeping IPC private to the workspace instead of registering entries in the host-global abstract socket namespace.
3. **Private mount-namespace `.img` mounts (`unshare(CLONE_NEWNS)` + `MS_SLAVE` under `<workspace>/Mnt/`)**: Keeps container rootfs `.img` loop mounts isolated inside the container's own mount namespace tree instead of propagating global `/mnt/Droidspaces` mounts into the host Android mount table (`/proc/1/mountinfo` and app mount namespaces).

## What you get

- **A real Linux system, not a chroot, not a virtual machine.** Ubuntu, Debian, Fedora, Arch, Alpine, NixOS, OpenWrt and more boot with their own init as PID 1. Services, timers, `reboot` from inside the container, all of it works.
- **Networking that works out of the box.** NAT mode gives every container its own address and internet, with no setup. Gateway mode hands a container's LAN to an OpenWrt container that does DHCP, DNS and firewalling. Macvlan puts a container straight on a wired LAN with its own address from your router.
- **A desktop on your phone.** Anland or Termux:X11 for the display, VirGL or Qualcomm's Turnip for the GPU, and PulseAudio for sound, all started for you. Turn on the toggles, start the container, and the desktop environment appears with sound.
- **Hardware when you want it.** GPU, USB, sensors and block devices can be exposed to a container with one toggle. Docker and Podman run inside containers on every supported kernel.
- **Containers that stay up.** On Android a container can start at boot, before you unlock the phone, and keeps running **for months**, whether the app is open, closed or uninstalled. Everything lives in `/data/local/Droidspaces`.
- **The same binary on Linux.** Every feature of the CLI works the same on a Linux PC. Packages are built for aarch64, armhf, x86_64, x86 and riscv64.

## Requirements

**Android**

- A rooted device. **KernelSU is recommended**. Magisk and APatch work too.
- A kernel built with the options PDroidspaces / Droidspaces needs. Most stock kernels lack them. See the [kernel configuration guide](Documentation/Kernel-Configuration.md), or pick a phone from the [community-supported devices](Documentation/community-supported-devices.md) list, which links to ready-made kernels.
- Kernel 3.10 or newer. 4.9 and newer is where most distributions work well.

**Linux**

- Kernel 3.10 or newer and root. Any current desktop distribution has everything else. Run `sudo ./droidspaces check` to confirm.

## Get started

**Android**

1. Install the APK from the [latest release](https://github.com/yankedi/PDroidspaces-OSS/releases/latest), grant root, open it, and let it install the backend. Reboot when it asks.
2. Open the **Containers** tab, tap **+**, then **Repository**. Pick a distribution, tap **Download**, then **Install**, and walk through the setup.
3. Tap **Start**. Open the **Panel** tab and tap **Terminal** to get a shell.

The [Android installation guide](Documentation/Installation-Android.md) covers each step in detail.

**Linux**

The [Linux installation guide](Documentation/Installation-Linux.md) shows how to install the binary, where to get a rootfs and how to put it in an image file.

## Build with Nix Flake

PDroidspaces ships a `flake.nix` with reproducible static musl builds and a ready-to-use cross-compilation devShell:

```sh
nix build .#aarch64     # Static stripped aarch64 binary
nix build .#x86_64      # Static stripped x86_64 binary
nix build               # Static stripped native binary
nix develop             # DevShell with musl cross-compilers, clang-format, adb
```

## Screenshots

<table>
  <tr>
    <td width="33%" align="center"><img src="Documentation/resources/gallery/01-home.png" width="100%"><br>Home</td>
    <td width="33%" align="center"><img src="Documentation/resources/gallery/02-containers.png" width="100%"><br>Containers</td>
    <td width="33%" align="center"><img src="Documentation/resources/gallery/09-panel.png" width="100%"><br>Panel</td>
  </tr>
</table>

## Security

> [!WARNING]
>
> PDroidspaces is a privileged container runtime.
>
> Root inside a container is powerful, and a hostile root process can reach the host.
>
> Do not run code you do not trust in a container, and use a normal user with `sudo` for daily work, as you would on any Linux machine.
>
> Hardware access and privileged mode relax the remaining barriers further, so turn them on only when you need them.

## Documentation

Guides live in [Documentation/](Documentation/) (upstream's general documentation is also mirrored at [droidspaces.org/docs](https://www.droidspaces.org/docs/)):

| Page | What it covers |
|------|----------------|
| [Android installation](Documentation/Installation-Android.md) | From a rooted phone to a running container, in the app. |
| [Linux installation](Documentation/Installation-Linux.md) | Installing the binary and preparing a rootfs on a PC. |
| [Android app guide](Documentation/Usage-Android-App.md) | Every screen in the app and what it does. |
| [Container settings](Documentation/Features.md) | Each toggle and flag: what it does and when to use it. |
| [Linux CLI](Documentation/Linux-CLI.md) | Every command, flag and config file key. |
| [Networking from zero](Documentation/Networking-From-Zero.md) | How the network modes work, from IP addresses up to an OpenWrt gateway. |
| [Display, audio and desktop](Documentation/Graphics-and-Audio.md) | GPU acceleration, sound and a desktop environment on Android and Linux. |
| [Anland](Documentation/Anland.md) | A Wayland desktop on Android through the Anland app, for KDE Plasma and other Wayland compositors. |
| [Kernel configuration](Documentation/Kernel-Configuration.md) | Building an Android kernel with Droidspaces/PDroidspaces support. |
| [Recipes](Documentation/Cool-things-you-can-do.md) | A phone as a home server with Tailscale, Docker inside a container, and more. |
| [Troubleshooting](Documentation/Troubleshooting.md) | Symptoms, causes and fixes. |
| [Community-supported devices](Documentation/community-supported-devices.md) | Phones known to run Droidspaces, with kernel sources. |
| [Nix/NixOS](Documentation/Nix-NixOS.md) | Building binaries with Nix Flake and configuring a NixOS container. |
| [Uninstallation](Documentation/Uninstallation.md) | Removing PDroidspaces / Droidspaces from Android or Linux. |

## Community and contributing

Bugs and feature requests (including fork-specific low-intrusion isolation changes): [GitHub issues](https://github.com/yankedi/PDroidspaces-OSS/issues).

Please do **not** report PDroidspaces-specific issues or requests for host-footprint isolation to upstream [ravindu644/Droidspaces-OSS](https://github.com/ravindu644/Droidspaces-OSS), as those changes live solely in this fork.

Code contributions start with [CONTRIBUTING.md](CONTRIBUTING.md).

## Acknowledgements & Credits

Special thanks to the original Droidspaces project team:

- **[Droidspaces-OSS](https://github.com/ravindu644/Droidspaces-OSS)** by **[ravindu644](https://github.com/ravindu644)** and all upstream contributors for building the core container runtime, Android app, SELinux policy, rootfs ecosystem, and documentation that PDroidspaces is based on.
- [LXC](https://github.com/lxc/lxc), the architectural inspiration.
- [BusyBox](https://busybox.net/), the static binary the app uses for extraction and setup ([upstream Droidspaces build](https://github.com/Droidspaces/busybox-droidspaces), commit d14464f1).
- [ReTerminal](https://github.com/RohitKushvaha01/ReTerminal), [Termux](https://github.com/termux/termux-app) and [LXC-Manager](https://github.com/Container-On-Android/LXC-Manager), the terminal emulator backend.
- [JetBrains Mono](https://www.jetbrains.com/legalforms/fonts/), the monospace typeface in the app, under the [SIL Open Font License 1.1](https://scripts.sil.org/OFL).

## License

[GNU General Public License v3.0](./LICENSE).

Copyright (C) 2026 [ravindu644](https://github.com/ravindu644) and Droidspaces contributors.
PDroidspaces fork modifications by [yankedi](https://github.com/yankedi).
