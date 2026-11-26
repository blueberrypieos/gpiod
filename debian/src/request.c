/*
 * SPDX-License-Identifier: BSD-2-Clause
 * Copyright (c) 2026 The Blueberry Pie OS Authors
 */

#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include "internal.h"

static int
make_config(struct pie_gpio_request_config *gpio, struct pie_gpio_line_settings *settings,
    const unsigned int *offsets, size_t num, const struct gpiod_line_config *config,
    const struct gpiod_request_config *req_cfg)
{
	*gpio = (struct pie_gpio_request_config) {
		.consumer = req_cfg != NULL ? req_cfg->consumer : NULL,
		.event_buffer_size = req_cfg != NULL ? (unsigned int)req_cfg->event_buffer_size : 0,
		.num_lines = (unsigned int)num,
		.offsets = offsets,
		.settings = settings,
	};
	for (size_t i = 0; i < num; i++) {
		struct gpiod_line_settings effective;
		int at = config_index(config, offsets[i]);

		if (at < 0) {
			settings_defaults(&effective);
		} else {
			effective = config->settings[at];
		}
		if (i < config->num_output_values) {
			effective.output = config->output_values[i];
		}
		if (settings_to_gpio(&effective, &settings[i]) < 0) {
			return -1;
		}
	}
	return 0;
}

EXPORT struct gpiod_line_request *
gpiod_chip_request_lines(struct gpiod_chip *chip, struct gpiod_request_config *req_cfg,
    struct gpiod_line_config *line_cfg)
{
	struct pie_gpio_line_settings settings[PIE_GPIO_MAX_LINES];
	struct pie_gpio_request_config config;
	struct gpiod_line_request *request;
	int err;

	if (chip == NULL || line_cfg == NULL || line_cfg->num == 0) {
		errno = EINVAL;
		return NULL;
	}
	if (make_config(&config, settings, line_cfg->offsets, line_cfg->num, line_cfg, req_cfg) < 0) {
		return NULL;
	}
	request = calloc(1, sizeof(*request));
	if (request == NULL) {
		errno = ENOMEM;
		return NULL;
	}
	request->gpio = pie_gpio_request_lines(chip->gpio, &config);
	if (request->gpio == NULL) {
		err = errno;
		free(request);
		errno = err;
		return NULL;
	}
	request->num = pie_gpio_request_num_lines(request->gpio);
	pie_gpio_request_offsets(request->gpio, request->offsets, PIE_GPIO_MAX_LINES);
	return request;
}

EXPORT void
gpiod_line_request_release(struct gpiod_line_request *request)
{
	int err = errno;

	if (request != NULL) {
		pie_gpio_request_release(request->gpio);
		free(request);
	}
	errno = err;
}

EXPORT const char *
gpiod_line_request_get_chip_name(struct gpiod_line_request *request)
{
	return pie_gpio_request_chip_name(request->gpio);
}

EXPORT size_t
gpiod_line_request_get_num_requested_lines(struct gpiod_line_request *request)
{
	return pie_gpio_request_num_lines(request->gpio);
}

EXPORT size_t
gpiod_line_request_get_requested_offsets(struct gpiod_line_request *request, unsigned int *offsets,
    size_t max_offsets)
{
	size_t n = request->num < max_offsets ? request->num : max_offsets;

	return pie_gpio_request_offsets(request->gpio, offsets, (unsigned int)n);
}

static int
request_index(const struct gpiod_line_request *request, unsigned int offset)
{
	for (size_t i = 0; i < request->num; i++) {
		if (request->offsets[i] == offset) {
			return (int)i;
		}
	}
	errno = EINVAL;
	return -1;
}

EXPORT int
gpiod_line_request_get_values_subset(struct gpiod_line_request *request, size_t num_values,
    const unsigned int *offsets, enum gpiod_line_value *values)
{
	uint64_t mask = 0, out;

	if (num_values == 0) {
		return 0;
	}
	if (offsets == NULL || values == NULL) {
		errno = EINVAL;
		return -1;
	}
	for (size_t i = 0; i < num_values; i++) {
		int at = request_index(request, offsets[i]);
		if (at < 0) {
			return -1;
		}
		mask |= UINT64_C(1) << at;
	}
	if (pie_gpio_request_get_values(request->gpio, mask, &out) < 0) {
		return -1;
	}
	for (size_t i = 0; i < num_values; i++) {
		int at = request_index(request, offsets[i]);
		values[i] = out & (UINT64_C(1) << at) ? GPIOD_LINE_VALUE_ACTIVE : GPIOD_LINE_VALUE_INACTIVE;
	}
	return 0;
}

EXPORT int
gpiod_line_request_get_values(struct gpiod_line_request *request, enum gpiod_line_value *values)
{
	return gpiod_line_request_get_values_subset(request, request->num, request->offsets, values);
}

EXPORT enum gpiod_line_value
gpiod_line_request_get_value(struct gpiod_line_request *request, unsigned int offset)
{
	enum gpiod_line_value value;

	if (gpiod_line_request_get_values_subset(request, 1, &offset, &value) < 0) {
		return GPIOD_LINE_VALUE_ERROR;
	}
	return value;
}

EXPORT int
gpiod_line_request_set_values_subset(struct gpiod_line_request *request, size_t num_values,
    const unsigned int *offsets, const enum gpiod_line_value *values)
{
	uint64_t mask = 0, out = 0;

	if (num_values == 0) {
		return 0;
	}
	if (offsets == NULL || values == NULL) {
		errno = EINVAL;
		return -1;
	}
	for (size_t i = 0; i < num_values; i++) {
		int at = request_index(request, offsets[i]);
		uint64_t bit;

		if (at < 0) {
			return -1;
		}
		if (values[i] != GPIOD_LINE_VALUE_INACTIVE && values[i] != GPIOD_LINE_VALUE_ACTIVE) {
			errno = EINVAL;
			return -1;
		}
		bit = UINT64_C(1) << at;
		mask |= bit;
		if (values[i] == GPIOD_LINE_VALUE_ACTIVE) {
			out |= bit;
		} else {
			out &= ~bit;
		}
	}
	return pie_gpio_request_set_values(request->gpio, mask, out);
}

EXPORT int
gpiod_line_request_set_values(struct gpiod_line_request *request, const enum gpiod_line_value *values)
{
	return gpiod_line_request_set_values_subset(request, request->num, request->offsets, values);
}

EXPORT int
gpiod_line_request_set_value(struct gpiod_line_request *request, unsigned int offset,
    enum gpiod_line_value value)
{
	return gpiod_line_request_set_values_subset(request, 1, &offset, &value);
}

EXPORT int
gpiod_line_request_reconfigure_lines(struct gpiod_line_request *request, struct gpiod_line_config *config)
{
	struct pie_gpio_line_settings settings[PIE_GPIO_MAX_LINES];
	struct pie_gpio_request_config gpio;

	if (config == NULL) {
		errno = EINVAL;
		return -1;
	}
	if (make_config(&gpio, settings, request->offsets, request->num, config, NULL) < 0) {
		return -1;
	}
	return pie_gpio_request_reconfigure(request->gpio, &gpio);
}

EXPORT int
gpiod_line_request_get_fd(struct gpiod_line_request *request)
{
	return pie_gpio_request_fd(request->gpio);
}

EXPORT int
gpiod_line_request_wait_edge_events(struct gpiod_line_request *request, int64_t timeout_ns)
{
	return pie_gpio_request_wait_edge_events(request->gpio, timeout_ns);
}

EXPORT int
gpiod_line_request_read_edge_events(struct gpiod_line_request *request, struct gpiod_edge_event_buffer *buffer,
    size_t max_events)
{
	int count;

	if (buffer == NULL) {
		errno = EINVAL;
		return -1;
	}
	buffer->num = 0;
	if (max_events > buffer->capacity) {
		max_events = buffer->capacity;
	}
	if (max_events == 0) {
		return 0;
	}
	count = pie_gpio_request_read_edge_events(request->gpio, buffer->raw_events, max_events);
	if (count < 0) {
		return -1;
	}
	for (int i = 0; i < count; i++) {
		const struct pie_gpio_edge_event *raw = &buffer->raw_events[i];
		buffer->events[i] = (struct gpiod_edge_event) {
			.type = (enum gpiod_edge_event_type)raw->type,
			.timestamp = raw->timestamp_ns,
			.offset = raw->offset,
			.global_seqno = (unsigned long)raw->seqno,
			.line_seqno = (unsigned long)raw->line_seqno,
		};
	}
	buffer->num = (size_t)count;
	return count;
}
