<!--
title: Nix/NixOS
section: Reference
order: 3
desc: 使用 Nix Flake 构建 PDroidspaces 静态二进制，并在容器中运行 NixOS：构建 tarball、导入兼容性模块，并尝试实验性的 Finix 系统。
keywords: nixos, droidspaces, pdroidspaces, nix, flake, container, android, finix, containerized
-->

# Nix 与 NixOS

## 使用 Nix Flake 构建 PDroidspaces 二进制

可以直接通过本仓库的 Flake 构建静态 musl 版 PDroidspaces 二进制，或进入交叉编译开发环境：

```sh
nix build github:yankedi/PDroidspaces-OSS#aarch64
nix build github:yankedi/PDroidspaces-OSS#default
nix develop github:yankedi/PDroidspaces-OSS
```

支持的二进制输出：`default`（当前宿主架构静态 musl）、`aarch64`、`x86_64`、`armhf`、`x86` 和 `riscv64`。

## 构建 NixOS tarball

本仓库的 flake 会为 PDroidspaces / Droidspaces 构建一个最小化的 NixOS rootfs：

```sh
nix build github:yankedi/PDroidspaces-OSS#nixosDroidspacesTarballs.aarch64-linux.minimal
```

如果内核为 5.4 或更旧，请改用固定到 systemd 259 的变体。systemd 260 已放弃对这些内核的支持。

```sh
nix build github:yankedi/PDroidspaces-OSS#nixosDroidspacesTarballs.aarch64-linux.minimal-with-systemd-v259
```

用 App 的 **从文件安装** 安装构建结果，或在 Linux 上把 `--rootfs` 指向解压出的目录。启动后即可进行配置。

## 为 PDroidspaces 配置 NixOS

把 `working-droidspaces-rootfs-minimal` 模块导入你的系统：

```nix
# flake.nix
droidspaces.url = "github:yankedi/PDroidspaces-OSS";

# configuration
{inputs, ...}: {
  imports = [inputs.droidspaces.nixosModules.working-droidspaces-rootfs-minimal];
}
```

如果内核为 5.4 或更旧，请把 nixpkgs 固定到 systemd 仍支持该内核的版本：

```nix
nixpkgs-with-systemd-v259.url = "github:NixOS/nixpkgs/b86751bc4085f48661017fa226dee99fab6c651b";
```

该模块也可以把你自己的配置构建成 PDroidspaces / Droidspaces tarball：

```sh
nix build .#<hostname>.config.system.build.tarball
```

## 不使用 systemd

把容器的自定义 init 设为 `/bin/sh`。你可以进入容器并把它当作 shell 环境使用，不会有任何服务运行。

## Finix（实验性）

Finix 是一个实验性的类 NixOS 系统，使用 finit 而不是 systemd 作为 init：

```sh
nix build github:yankedi/PDroidspaces-OSS#finixDroidspacesTarballs.aarch64-linux.experimental
```

---

上一页：[社区支持的设备](community-supported-devices.md) | 下一页：[卸载](Uninstallation.md)
