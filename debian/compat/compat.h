/*
 * SPDX-License-Identifier: BSD-2-Clause
 * Copyright (c) 2026 The Blueberry Pie OS Authors
 */
/*
 * ppoll for the tools. Its signal mask must be NULL: any other fails with
 * ENOTSUP.
 */

#ifndef PIE_GPIOD_COMPAT_H
#define PIE_GPIOD_COMPAT_H

#include <poll.h>
#include <signal.h>
#include <time.h>

int ppoll(struct pollfd *fds, nfds_t nfds, const struct timespec *timeout, const sigset_t *sigmask);

#endif
