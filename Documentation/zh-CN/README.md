[English](../../README.md) | 简体中文

<img src="../resources/readme/hero-zh.png" alt="真正的 Linux，运行在 Android 上，systemd 等功能一应俱全。PDroidspaces 直接在手机自身的内核上运行完整的 Linux 发行版。" width="100%">

[![Latest release](https://img.shields.io/github/v/release/yankedi/PDroidspaces-OSS?label=Release&style=for-the-badge)](https://github.com/yankedi/PDroidspaces-OSS/releases/latest)
[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg?style=for-the-badge)](../../LICENSE)
[![Upstream](https://img.shields.io/badge/Upstream-Droidspaces--OSS-1F6FEB?style=for-the-badge&logo=github)](https://github.com/ravindu644/Droidspaces-OSS)

# PDroidspaces

**PDroidspaces**（`P` 意为 Privacy / 隐私）是基于 [ravindu644](https://github.com/ravindu644) 与原项目组开发的 [Droidspaces-OSS](https://github.com/ravindu644/Droidspaces-OSS) 的低侵入隐私分支。

PDroidspaces 在已 root 的 Android 手机或 Linux PC 上，以容器方式运行完整的 Linux 发行版。每个容器都在宿主机内核上启动自己的 init 系统，无论是 systemd、OpenRC 还是其他。本分支专注于**保持对 Android 宿主系统的最小侵入**，将运行时的 PTY、IPC 套接字与根文件系统挂载收敛在私有命名空间与工作目录中，避免污染宿主机全局视图。它与上游的容器、配置文件、SELinux 策略（`droidspacesd`）、`/data/local/Droidspaces` 工作目录以及 `droidspaces` CLI 命令保持完全兼容，可原地平滑替换。

**这并非模拟器，也不是虚拟机**，程序以原生速度运行。所有功能都由一个不到 400 KB 的静态二进制完成，Android 应用则负责驱动它，让你无需终端即可上手。

## 最小化宿主机侵入（本分支新增）

PDroidspaces 的设计目标是尽可能保持 Android 宿主系统的整洁与低侵入。相较于上游 Droidspaces-OSS，本分支引入三项隔离改动，将运行时资源收敛在容器与工作目录私有范围内：

1. **独立 `devpts` 会话 PTY（`fsopen`/`fsconfig`/`fsmount` + `TIOCGPTPEER`）**：在独立挂载的私有 `devpts` 实例中分配容器会话 PTY，不再占用宿主机 `/dev/pts`，避免在 Android 宿主机中产生容器会话 PTY 节点。
2. **私有文件系统 Unix Socket（`<workspace>/Sock/`）**：使用 `<workspace>/Sock/daemon.sock` 与 `<workspace>/Sock/cmd/<safe>.cmd` 文件系统套接字（Android 端权限 `0700`/`0600`，Linux 端 `0750`/`0660 root:droidspaces`）替代全局 `@droidspaces*` 抽象命名空间套接字，将 IPC 通信收束在工作目录权限边界内，不再注册到宿主机全局抽象套接字表。
3. **私有挂载命名空间挂载 `.img` 根文件系统（`unshare(CLONE_NEWNS)` + `MS_SLAVE` 于 `<workspace>/Mnt/`）**：将容器 `.img` 稀疏镜像与 loop 设备挂载隔离在容器私有挂载命名空间树内，不再向 Android 宿主机全局挂载表（`/proc/1/mountinfo` 及各应用挂载命名空间）传播 `/mnt/Droidspaces` 等挂载点。

## 你能得到什么

- **真正的 Linux 系统，不是 chroot，也不是虚拟机：** Ubuntu、Debian、Fedora、Arch、Alpine、NixOS、OpenWrt 等发行版都以自己的 init 作为 PID 1 启动。服务、定时器、在容器内执行 `reboot`，一切都能正常工作。
- **开箱即用的网络：** NAT 模式让每个容器无需任何配置就拥有自己的地址和互联网访问。网关模式把容器的 LAN 交给一个 OpenWrt 容器，由它负责 DHCP、DNS 和防火墙。Macvlan 则让容器直接接入有线局域网，从路由器获取自己的地址。
- **运行在手机上的桌面环境：** 显示用 Anland 或 Termux:X11，GPU 用 VirGL 或高通的 Turnip，声音用 PulseAudio，全部自动启动。打开开关、启动容器，桌面环境就会带着声音出现。
- **需要时能访问硬件：** GPU、USB、传感器和块设备都可以通过一个开关暴露给容器。Docker 和 Podman 能在所有受支持内核上的容器内运行。
- **长期运行的容器：** 在 Android 上，容器可以在开机时启动，早于你解锁手机，并且**持续运行数月**，无论应用是打开、关闭还是已卸载。一切都存放在 `/data/local/Droidspaces`。
- **Linux 上是同一个二进制：** CLI 的每个功能在 Linux PC 上表现一致。软件包构建涵盖 aarch64、armhf、x86_64、x86 和 riscv64。

## 系统要求

**Android**

- 已 root 的设备。**推荐 KernelSU**，Magisk 和 APatch 也可以。
- 内核需启用 PDroidspaces / Droidspaces 所需的选项。多数原厂内核都没有。参见[内核配置指南](Kernel-Configuration.md)，或从[社区支持的设备](community-supported-devices.md)列表中挑选手机，该列表会链接到现成的内核。
- 内核 3.10 或更新。4.9 及以上是大多数发行版工作良好的版本。

**Linux**

- 内核 3.10 或更新，并具备 root 权限。任何当前的主流桌面发行版都已具备其余条件。运行 `sudo ./droidspaces check` 确认。

## 快速开始

**Android**

1. 从[最新发行版](https://github.com/yankedi/PDroidspaces-OSS/releases/latest)安装 APK，授予 root 权限，打开应用，让它安装后端。它提示时重启。
2. 打开 **容器** 标签页，点击 **+**，再点 **仓库**。选择一个发行版，点 **下载**，再点 **安装**，然后按向导完成设置。
3. 点击 **启动**。打开 **面板** 标签页，点 **终端** 即可获得一个 shell。

[Android 安装指南](Installation-Android.md)详细介绍了每一步。

**Linux**

[Linux 安装指南](Installation-Linux.md)介绍如何安装二进制、从哪里获取 rootfs，以及如何把它放进镜像文件。

## 使用 Nix Flake 构建

PDroidspaces 仓库内置了 `flake.nix`，可开箱进行可复现的 musl 静态交叉编译并提供完整的开发 Shell：

```sh
nix build .#aarch64     # 构建静态 stripped aarch64 二进制
nix build .#x86_64      # 构建静态 stripped x86_64 二进制
nix build               # 构建当前架构静态 stripped 二进制
nix develop             # 进入含 musl 交叉工具链、clang-format、adb 的开发环境
```

## 截图

<table>
  <tr>
    <td width="33%" align="center"><img src="../resources/gallery/01-home.png" width="100%"><br>首页</td>
    <td width="33%" align="center"><img src="../resources/gallery/02-containers.png" width="100%"><br>容器</td>
    <td width="33%" align="center"><img src="../resources/gallery/09-panel.png" width="100%"><br>面板</td>
  </tr>
</table>

## 安全

> [!WARNING]
>
> PDroidspaces 是一个特权容器运行时。
>
> 容器内的 root 权限很强大，恶意的 root 进程可以触达宿主机。
>
> 不要在容器中运行你不信任的代码，日常操作请像在任何 Linux 机器上一样，使用普通用户配合 `sudo`。
>
> 硬件访问和特权模式会进一步放宽剩余的防护，因此只在需要时开启。

## 文档

完整中文指南位于 [Documentation/zh-CN/](.)（上游通用文档亦发布于 [droidspaces.org/docs](https://www.droidspaces.org/docs/)）：

| 页面 | 内容 |
|------|------|
| [Android 安装](Installation-Android.md) | 从已 root 的手机，到在应用里跑起一个容器。 |
| [Linux 安装](Installation-Linux.md) | 在 PC 上安装二进制并准备 rootfs。 |
| [Android 应用指南](Usage-Android-App.md) | 应用中的每个界面及其作用。 |
| [容器设置](Features.md) | 每个开关和参数：做什么，什么时候用。 |
| [Linux CLI](Linux-CLI.md) | 每条命令、参数和配置文件键。 |
| [从零开始的网络基础](Networking-From-Zero.md) | 网络模式如何工作，从 IP 地址一直讲到 OpenWrt 网关。 |
| [显示、音频与桌面](Graphics-and-Audio.md) | Android 和 Linux 上的 GPU 加速、声音与桌面环境。 |
| [Anland](Anland.md) | 通过 Anland 应用在 Android 上运行 Wayland 桌面，适用于 KDE Plasma 等 Wayland 合成器。 |
| [内核配置](Kernel-Configuration.md) | 构建支持 Droidspaces/PDroidspaces 的 Android 内核。 |
| [实用配方](Cool-things-you-can-do.md) | 用 Tailscale 把手机变成家庭服务器、在容器里跑 Docker，以及更多。 |
| [故障排查](Troubleshooting.md) | 症状、原因和解决办法。 |
| [社区支持的设备](community-supported-devices.md) | 已知可运行 Droidspaces 的手机及其内核源码。 |
| [Nix/NixOS](Nix-NixOS.md) | 使用 Nix Flake 构建二进制并配置 NixOS 容器。 |
| [卸载](Uninstallation.md) | 从 Android 或 Linux 上移除 PDroidspaces / Droidspaces。 |

## 社区与贡献

Bug 反馈与功能建议（含本分支的低侵入隔离改动）：[GitHub issues](https://github.com/yankedi/PDroidspaces-OSS/issues)。

请**不要**将 PDroidspaces 分支特有问题或宿主机低侵入隔离相关需求提交到上游 [ravindu644/Droidspaces-OSS](https://github.com/ravindu644/Droidspaces-OSS)，这类改动仅由本分支独立维护。

代码贡献请先阅读 [CONTRIBUTING.md](./CONTRIBUTING.md)。

## 鸣谢

谨向原项目团队致以诚挚感谢：

- **[Droidspaces-OSS](https://github.com/ravindu644/Droidspaces-OSS)** 及其原作者 **[ravindu644](https://github.com/ravindu644)** 与全体上游贡献者：PDroidspaces 基于该项目的核心容器运行时、Android 应用、SELinux 策略、rootfs 生态及完善文档构建而成。
- [LXC](https://github.com/lxc/lxc)，架构上的灵感来源。
- [BusyBox](https://busybox.net/)，应用用于解压和初始化的静态二进制（[上游 Droidspaces 构建](https://github.com/Droidspaces/busybox-droidspaces)，提交 d14464f1）。
- [ReTerminal](https://github.com/RohitKushvaha01/ReTerminal)、[Termux](https://github.com/termux/termux-app) 和 [LXC-Manager](https://github.com/Container-On-Android/LXC-Manager)，终端模拟器后端。
- [JetBrains Mono](https://www.jetbrains.com/legalforms/fonts/)，应用中的等宽字体，遵循 [SIL Open Font License 1.1](https://scripts.sil.org/OFL)。

## 许可证

[GNU General Public License v3.0](../../LICENSE)。

版权所有 (C) 2026 [ravindu644](https://github.com/ravindu644) 及 Droidspaces 贡献者。
PDroidspaces 分支修改由 [yankedi](https://github.com/yankedi) 维护。
