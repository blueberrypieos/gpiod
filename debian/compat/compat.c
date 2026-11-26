/*
 * SPDX-License-Identifier: BSD-2-Clause
 * Copyright (c) 2026 The Blueberry Pie OS Authors
 */

#include <errno.h>
#include <limits.h>
#include <stdint.h>

#include "compat.h"

static int64_t
now_ms(void)
{
	struct timespec ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (int64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

int
ppoll(struct pollfd *fds, nfds_t nfds, const struct timespec *timeout, const sigset_t *sigmask)
{
	int64_t left, deadline;
	int ret;

	if (sigmask != NULL) {
		errno = ENOTSUP;
		return -1;
	}
	if (timeout == NULL) {
		return poll(fds, nfds, -1);
	}
	if (timeout->tv_sec < 0 || timeout->tv_nsec < 0 || timeout->tv_nsec >= 1000000000) {
		errno = EINVAL;
		return -1;
	}
	if (timeout->tv_sec > (INT64_MAX - 1000) / 1000) {
		left = INT64_MAX / 2;
	} else {
		left = (int64_t)timeout->tv_sec * 1000 + (timeout->tv_nsec + 999999) / 1000000;
	}
	deadline = now_ms() + left;
	for (;;) {
		ret = poll(fds, nfds, left > INT_MAX ? INT_MAX : (int)left);
		if (ret != 0) {
			return ret;
		}
		left = deadline - now_ms();
		if (left <= 0) {
			return 0;
		}
	}
}
