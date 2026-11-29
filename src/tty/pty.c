/*
 * Droidspaces v7 - High-performance Container Runtime
 *
 * Copyright (C) 2026 ravindu644 <droidcasts@protonmail.com>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "droidspaces.h"

/* PTY Allocation */

/* Open master + slave from the ptmx node given. "/dev/ptmx" on the host;
 * inside a container "/dev/pts/ptmx", which is the newinstance node whatever
 * setup_devpts had to fall back to for /dev/ptmx itself.
 * TIOCGPTPEER (4.13+) opens slave directly from master fd.
 * Falls back to TIOCGPTN + path open for kernel 3.x. */
int ds_openpty(const char *ptmx, int *master, int *slave, char *name) {
  int m = open(ptmx, O_RDWR | O_NOCTTY | O_CLOEXEC);
  if (m < 0)
    return -1;

  /* best-effort: vendor 4.9 kernels may return EINVAL/EIO on newinstance
   * devpts mounts; kernel auto-unlocks if needed */
  int unlock = 0;
  (void)ioctl(m, TIOCSPTLCK, &unlock);

  /* try kernel 4.13+ path-free method first */
  int s = ioctl(m, TIOCGPTPEER, O_RDWR | O_NOCTTY | O_CLOEXEC);
  if (s >= 0) {
    if (name) {
      unsigned int ptyno;
      if (ioctl(m, TIOCGPTN, &ptyno) == 0) {
        snprintf(name, PATH_MAX, "/dev/pts/%u", ptyno);
      }
    }
  } else {
    /* fallback: build /dev/pts/N path */
    unsigned int ptyno;
    if (ioctl(m, TIOCGPTN, &ptyno) < 0)
      goto err;
    char pts_path[PATH_MAX];
    snprintf(pts_path, PATH_MAX, "/dev/pts/%u", ptyno);
    if (name)
      snprintf(name, PATH_MAX, "%s", pts_path);
    s = open(pts_path, O_RDWR | O_NOCTTY | O_CLOEXEC);
    if (s < 0)
      goto err;
  }

  *master = m;
  *slave = s;
  return 0;
err:
  close(m);
  return -1;
}

#ifndef __NR_fsopen
#define __NR_fsopen 430
#endif
#ifndef __NR_fsconfig
#define __NR_fsconfig 431
#endif
#ifndef __NR_fsmount
#define __NR_fsmount 432
#endif
#ifndef FSOPEN_CLOEXEC
#define FSOPEN_CLOEXEC 0x00000001
#endif
#ifndef FSMOUNT_CLOEXEC
#define FSMOUNT_CLOEXEC 0x00000001
#endif
#ifndef FSCONFIG_SET_FLAG
#define FSCONFIG_SET_FLAG 0
#endif
#ifndef FSCONFIG_SET_STRING
#define FSCONFIG_SET_STRING 1
#endif
#ifndef FSCONFIG_CMD_CREATE
#define FSCONFIG_CMD_CREATE 6
#endif
#ifndef MOUNT_ATTR_NOSUID
#define MOUNT_ATTR_NOSUID 0x00000002
#endif
#ifndef MOUNT_ATTR_NOEXEC
#define MOUNT_ATTR_NOEXEC 0x00000008
#endif

/* Allocate master + slave from a detached anonymous devpts superblock via the
 * Linux 5.2+ mount API (fsopen/fsconfig/fsmount + TIOCGPTPEER).  Because the
 * mount descriptor is closed immediately after opening ptmx and never attached
 * to any directory, neither host /dev/pts nor /proc/self/mountinfo sees the
 * intermediate root-owned PTY.  Falls back to /dev/ptmx on older kernels. */
int ds_openpty_private(int *master, int *slave) {
  int fsfd = (int)syscall(__NR_fsopen, "devpts", FSOPEN_CLOEXEC);
  if (fsfd < 0)
    return ds_openpty("/dev/ptmx", master, slave, NULL);

  if (syscall(__NR_fsconfig, fsfd, FSCONFIG_SET_FLAG, "newinstance", NULL, 0) <
          0 ||
      syscall(__NR_fsconfig, fsfd, FSCONFIG_SET_STRING, "ptmxmode", "0666", 0) <
          0 ||
      syscall(__NR_fsconfig, fsfd, FSCONFIG_SET_STRING, "mode", "0620", 0) <
          0 ||
      syscall(__NR_fsconfig, fsfd, FSCONFIG_CMD_CREATE, NULL, NULL, 0) < 0) {
    close(fsfd);
    return ds_openpty("/dev/ptmx", master, slave, NULL);
  }

  int mntfd = (int)syscall(__NR_fsmount, fsfd, FSMOUNT_CLOEXEC,
                           MOUNT_ATTR_NOSUID | MOUNT_ATTR_NOEXEC);
  close(fsfd);
  if (mntfd < 0)
    return ds_openpty("/dev/ptmx", master, slave, NULL);

  int m = openat(mntfd, "ptmx", O_RDWR | O_NOCTTY | O_CLOEXEC);
  close(mntfd);
  if (m < 0)
    return ds_openpty("/dev/ptmx", master, slave, NULL);

  int unlock = 0;
  (void)ioctl(m, TIOCSPTLCK, &unlock);

  int s = ioctl(m, TIOCGPTPEER, O_RDWR | O_NOCTTY | O_CLOEXEC);
  if (s < 0) {
    close(m);
    return ds_openpty("/dev/ptmx", master, slave, NULL);
  }

  *master = m;
  *slave = s;
  return 0;
}

int ds_terminal_create(struct ds_tty_info *tty) {
  if (ds_openpty("/dev/ptmx", &tty->master, &tty->slave, tty->name) < 0) {
    ds_error("openpty failed: %s", strerror(errno));
    return -1;
  }

  /* tty group ownership + permissions */
  if (fchown(tty->slave, 0, 5) < 0) {
    /* best-effort, ignore */
  }
  fchmod(tty->slave, 0620);

  return 0;
}

int ds_terminal_set_stdfds(int fd) {
  if (dup2(fd, STDIN_FILENO) < 0)
    return -1;
  if (dup2(fd, STDOUT_FILENO) < 0)
    return -1;
  if (dup2(fd, STDERR_FILENO) < 0)
    return -1;
  return 0;
}

int ds_terminal_make_controlling(int fd) {
  /* Drop existing controlling terminal and session */
  setsid();

  /* Make fd the new controlling terminal */
  if (ioctl(fd, TIOCSCTTY, (char *)NULL) < 0) {
    ds_error("TIOCSCTTY failed: %s", strerror(errno));
    return -1;
  }

  return 0;
}

/* Termios / TIOS */

int ds_setup_tios(int fd, struct termios *old) {
  struct termios new_tios;

  if (!isatty(fd))
    return -1;

  if (tcgetattr(fd, old) < 0)
    return -1;

  /* Ignore signals during transition */
  signal(SIGTTIN, SIG_IGN);
  signal(SIGTTOU, SIG_IGN);

  new_tios = *old;

  /* Raw mode as LXC and SSH set it: cfmakeraw, which also forces 8N1 and
   * drops break handling (both moot on a pty), plus the flow-control and
   * job-control bits it leaves alone. OPOST goes with it: with ONLCR active
   * on the host PTY the line discipline would turn \n into \r\n and corrupt
   * TUI escape sequences from tmux, vim, etc. The container shell sets its
   * own ONLCR on the inner slave, so the translation happens exactly once. */
  cfmakeraw(&new_tios);
  new_tios.c_iflag |= IGNPAR;
  new_tios.c_iflag &= (tcflag_t) ~(IXANY | IXOFF);
#ifdef IUCLC
  new_tios.c_iflag &= (tcflag_t)~IUCLC;
#endif
  new_tios.c_lflag &= (tcflag_t) ~(TOSTOP | ECHOE | ECHOK);

  if (tcsetattr(fd, TCSAFLUSH, &new_tios) < 0)
    return -1;

  return 0;
}
