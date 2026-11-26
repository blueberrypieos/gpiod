/*
 * SPDX-License-Identifier: BSD-2-Clause
 * Copyright (c) 2026 The Blueberry Pie OS Authors
 */

#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

#include "internal.h"

void
settings_defaults(struct gpiod_line_settings *s)
{
	s->direction = GPIOD_LINE_DIRECTION_AS_IS;
	s->edge = GPIOD_LINE_EDGE_NONE;
	s->bias = GPIOD_LINE_BIAS_AS_IS;
	s->drive = GPIOD_LINE_DRIVE_PUSH_PULL;
	s->clock = GPIOD_LINE_CLOCK_MONOTONIC;
	s->active_low = false;
	s->debounce = 0;
	s->output = GPIOD_LINE_VALUE_INACTIVE;
}

int
settings_to_gpio(const struct gpiod_line_settings *s, struct pie_gpio_line_settings *gpio)
{
	if (s->debounce > UINT32_MAX) {
		errno = EINVAL;
		return -1;
	}
	*gpio = (struct pie_gpio_line_settings) {
		.direction = s->direction == GPIOD_LINE_DIRECTION_AS_IS &&
		    s->edge != GPIOD_LINE_EDGE_NONE ? GPIOD_LINE_DIRECTION_INPUT : s->direction,
		.edge = s->edge,
		.bias = s->bias,
		.drive = s->drive,
		.clock = s->clock,
		.active_low = s->active_low,
		.output_value = s->output == GPIOD_LINE_VALUE_ACTIVE,
		.debounce_us = (uint32_t)s->debounce,
	};
	return 0;
}

EXPORT struct gpiod_line_settings *
gpiod_line_settings_new(void)
{
	struct gpiod_line_settings *s = malloc(sizeof(*s));
	if (s == NULL) {
		errno = ENOMEM;
		return NULL;
	}
	settings_defaults(s);
	return s;
}

EXPORT void
gpiod_line_settings_free(struct gpiod_line_settings *settings)
{
	free(settings);
}

EXPORT void
gpiod_line_settings_reset(struct gpiod_line_settings *settings)
{
	settings_defaults(settings);
}

EXPORT struct gpiod_line_settings *
gpiod_line_settings_copy(struct gpiod_line_settings *settings)
{
	struct gpiod_line_settings *s = malloc(sizeof(*s));
	if (s == NULL) {
		errno = ENOMEM;
		return NULL;
	}
	*s = *settings;
	return s;
}

#define SETTER(name, field, type, first, last, fallback) \
EXPORT int \
gpiod_line_settings_set_ ## name(struct gpiod_line_settings *settings, type value) \
{ \
	if ((int)value < (int)(first) || (int)value > (int)(last)) { \
	        settings->field = fallback; \
	        errno = EINVAL; \
	        return -1; \
	} \
	settings->field = value; \
	return 0; \
} \
EXPORT type \
gpiod_line_settings_get_ ## name(struct gpiod_line_settings *settings) \
{ \
	return settings->field; \
}

SETTER(direction, direction, enum gpiod_line_direction, GPIOD_LINE_DIRECTION_AS_IS,
    GPIOD_LINE_DIRECTION_OUTPUT, GPIOD_LINE_DIRECTION_AS_IS)
SETTER(edge_detection, edge, enum gpiod_line_edge, GPIOD_LINE_EDGE_NONE, GPIOD_LINE_EDGE_BOTH,
    GPIOD_LINE_EDGE_NONE)
SETTER(drive, drive, enum gpiod_line_drive, GPIOD_LINE_DRIVE_PUSH_PULL, GPIOD_LINE_DRIVE_OPEN_SOURCE,
    GPIOD_LINE_DRIVE_PUSH_PULL)
SETTER(event_clock, clock, enum gpiod_line_clock, GPIOD_LINE_CLOCK_MONOTONIC, GPIOD_LINE_CLOCK_HTE,
    GPIOD_LINE_CLOCK_MONOTONIC)
SETTER(output_value, output, enum gpiod_line_value, GPIOD_LINE_VALUE_INACTIVE, GPIOD_LINE_VALUE_ACTIVE,
    GPIOD_LINE_VALUE_INACTIVE)

EXPORT int
gpiod_line_settings_set_bias(struct gpiod_line_settings *settings, enum gpiod_line_bias bias)
{
	if (bias != GPIOD_LINE_BIAS_AS_IS && bias != GPIOD_LINE_BIAS_DISABLED && bias != GPIOD_LINE_BIAS_PULL_UP &&
	    bias != GPIOD_LINE_BIAS_PULL_DOWN) {
		settings->bias = GPIOD_LINE_BIAS_AS_IS;
		errno = EINVAL;
		return -1;
	}
	settings->bias = bias;
	return 0;
}

EXPORT enum gpiod_line_bias
gpiod_line_settings_get_bias(struct gpiod_line_settings *settings)
{
	return settings->bias;
}

EXPORT void
gpiod_line_settings_set_active_low(struct gpiod_line_settings *settings, bool active_low)
{
	settings->active_low = active_low;
}

EXPORT bool
gpiod_line_settings_get_active_low(struct gpiod_line_settings *settings)
{
	return settings->active_low;
}

EXPORT void
gpiod_line_settings_set_debounce_period_us(struct gpiod_line_settings *settings, unsigned long period)
{
	settings->debounce = period;
}

EXPORT unsigned long
gpiod_line_settings_get_debounce_period_us(struct gpiod_line_settings *settings)
{
	return settings->debounce;
}

EXPORT struct gpiod_line_config *
gpiod_line_config_new(void)
{
	struct gpiod_line_config *c = calloc(1, sizeof(*c));
	if (c == NULL) {
		errno = ENOMEM;
	}
	return c;
}

EXPORT void
gpiod_line_config_free(struct gpiod_line_config *config)
{
	free(config);
}

EXPORT void
gpiod_line_config_reset(struct gpiod_line_config *config)
{
	memset(config, 0, sizeof(*config));
}

int
config_index(const struct gpiod_line_config *config, unsigned int offset)
{
	for (size_t i = 0; i < config->num; i++) {
		if (config->offsets[i] == offset) {
			return (int)i;
		}
	}
	return -1;
}

void
config_settings(const struct gpiod_line_config *config, size_t index,
    struct gpiod_line_settings *settings)
{
	*settings = config->settings[index];
	if (index < config->num_output_values) {
		settings->output = config->output_values[index];
	}
}

EXPORT int
gpiod_line_config_add_line_settings(struct gpiod_line_config *config, const unsigned int *offsets,
    size_t num_offsets, struct gpiod_line_settings *settings)
{
	struct gpiod_line_config next = *config;
	struct gpiod_line_settings defaults;

	if (num_offsets == 0 || offsets == NULL) {
		errno = EINVAL;
		return -1;
	}
	settings_defaults(&defaults);
	for (size_t i = 0; i < num_offsets; i++) {
		int at = config_index(&next, offsets[i]);
		if (at < 0) {
			if (next.num == PIE_GPIO_MAX_LINES) {
				errno = E2BIG;
				return -1;
			}
			at = (int)next.num++;
			next.offsets[at] = offsets[i];
		}
		next.settings[at] = settings != NULL ? *settings : defaults;
	}
	*config = next;
	return 0;
}

EXPORT struct gpiod_line_settings *
gpiod_line_config_get_line_settings(struct gpiod_line_config *config, unsigned int offset)
{
	int at = config_index(config, offset);
	if (at < 0) {
		errno = ENOENT;
		return NULL;
	}
	struct gpiod_line_settings effective;
	config_settings(config, (size_t)at, &effective);
	return gpiod_line_settings_copy(&effective);
}

EXPORT int
gpiod_line_config_set_output_values(struct gpiod_line_config *config, const enum gpiod_line_value *values,
    size_t num_values)
{
	if (num_values > PIE_GPIO_MAX_LINES) {
		errno = E2BIG;
		return -1;
	}
	if (num_values != 0 && values == NULL) {
		errno = EINVAL;
		return -1;
	}
	for (size_t i = 0; i < num_values; i++) {
		if (values[i] != GPIOD_LINE_VALUE_INACTIVE && values[i] != GPIOD_LINE_VALUE_ACTIVE) {
			errno = EINVAL;
			return -1;
		}
	}
	if (num_values != 0) {
		memcpy(config->output_values, values, num_values * sizeof(*values));
	}
	config->num_output_values = num_values;
	return 0;
}

EXPORT size_t
gpiod_line_config_get_num_configured_offsets(struct gpiod_line_config *config)
{
	return config->num;
}

EXPORT size_t
gpiod_line_config_get_configured_offsets(struct gpiod_line_config *config, unsigned int *offsets,
    size_t max_offsets)
{
	size_t n = config->num < max_offsets ? config->num : max_offsets;
	if (offsets != NULL) {
		memcpy(offsets, config->offsets, n * sizeof(*offsets));
	}
	return offsets != NULL ? n : 0;
}

EXPORT struct gpiod_request_config *
gpiod_request_config_new(void)
{
	struct gpiod_request_config *c = calloc(1, sizeof(*c));
	if (c == NULL) {
		errno = ENOMEM;
	}
	return c;
}

EXPORT void
gpiod_request_config_free(struct gpiod_request_config *config)
{
	free(config);
}

EXPORT void
gpiod_request_config_set_consumer(struct gpiod_request_config *config, const char *consumer)
{
	if (consumer == NULL) {
		config->consumer[0] = '\0';
	} else {
		strlcpy(config->consumer, consumer, sizeof(config->consumer));
	}
}

EXPORT const char *
gpiod_request_config_get_consumer(struct gpiod_request_config *config)
{
	return config->consumer[0] != '\0' ? config->consumer : NULL;
}

EXPORT void
gpiod_request_config_set_event_buffer_size(struct gpiod_request_config *config, size_t event_buffer_size)
{
	config->event_buffer_size = event_buffer_size > UINT_MAX ? UINT_MAX : event_buffer_size;
}

EXPORT size_t
gpiod_request_config_get_event_buffer_size(struct gpiod_request_config *config)
{
	return config->event_buffer_size;
}

EXPORT void
gpiod_line_info_free(struct gpiod_line_info *info)
{
	free(info);
}

EXPORT struct gpiod_line_info *
gpiod_line_info_copy(struct gpiod_line_info *info)
{
	struct gpiod_line_info *c = malloc(sizeof(*c));
	if (c == NULL) {
		errno = ENOMEM;
		return NULL;
	}
	*c = *info;
	return c;
}

EXPORT unsigned int
gpiod_line_info_get_offset(struct gpiod_line_info *info)
{
	return info->info.offset;
}

EXPORT const char *
gpiod_line_info_get_name(struct gpiod_line_info *info)
{
	return info->info.name[0] != '\0' ? info->info.name : NULL;
}

EXPORT bool
gpiod_line_info_is_used(struct gpiod_line_info *info)
{
	return info->info.used;
}

EXPORT const char *
gpiod_line_info_get_consumer(struct gpiod_line_info *info)
{
	return info->info.consumer[0] != '\0' ? info->info.consumer : NULL;
}

EXPORT enum gpiod_line_direction
gpiod_line_info_get_direction(struct gpiod_line_info *info)
{
	return (enum gpiod_line_direction)info->info.settings.direction;
}

EXPORT enum gpiod_line_edge
gpiod_line_info_get_edge_detection(struct gpiod_line_info *info)
{
	return (enum gpiod_line_edge)info->info.settings.edge;
}

EXPORT enum gpiod_line_bias
gpiod_line_info_get_bias(struct gpiod_line_info *info)
{
	return (enum gpiod_line_bias)info->info.settings.bias;
}

EXPORT enum gpiod_line_drive
gpiod_line_info_get_drive(struct gpiod_line_info *info)
{
	return (enum gpiod_line_drive)info->info.settings.drive;
}

EXPORT bool
gpiod_line_info_is_active_low(struct gpiod_line_info *info)
{
	return info->info.settings.active_low != 0;
}

EXPORT bool
gpiod_line_info_is_debounced(struct gpiod_line_info *info)
{
	return info->info.settings.debounce_us != 0;
}

EXPORT unsigned long
gpiod_line_info_get_debounce_period_us(struct gpiod_line_info *info)
{
	return info->info.settings.debounce_us;
}

EXPORT enum gpiod_line_clock
gpiod_line_info_get_event_clock(struct gpiod_line_info *info)
{
	return (enum gpiod_line_clock)info->info.settings.clock;
}

EXPORT void
gpiod_info_event_free(struct gpiod_info_event *event)
{
	free(event);
}

EXPORT enum gpiod_info_event_type
gpiod_info_event_get_event_type(struct gpiod_info_event *event)
{
	return event->type;
}

EXPORT uint64_t
gpiod_info_event_get_timestamp_ns(struct gpiod_info_event *event)
{
	return event->timestamp;
}

EXPORT struct gpiod_line_info *
gpiod_info_event_get_line_info(struct gpiod_info_event *event)
{
	return &event->info;
}

EXPORT void
gpiod_edge_event_free(struct gpiod_edge_event *event)
{
	free(event);
}

EXPORT struct gpiod_edge_event *
gpiod_edge_event_copy(struct gpiod_edge_event *event)
{
	struct gpiod_edge_event *c = malloc(sizeof(*c));
	if (c == NULL) {
		errno = ENOMEM;
		return NULL;
	}
	*c = *event;
	return c;
}

EXPORT enum gpiod_edge_event_type
gpiod_edge_event_get_event_type(struct gpiod_edge_event *event)
{
	return event->type;
}

EXPORT uint64_t
gpiod_edge_event_get_timestamp_ns(struct gpiod_edge_event *event)
{
	return event->timestamp;
}

EXPORT unsigned int
gpiod_edge_event_get_line_offset(struct gpiod_edge_event *event)
{
	return event->offset;
}

EXPORT unsigned long
gpiod_edge_event_get_global_seqno(struct gpiod_edge_event *event)
{
	return event->global_seqno;
}

EXPORT unsigned long
gpiod_edge_event_get_line_seqno(struct gpiod_edge_event *event)
{
	return event->line_seqno;
}

#define EVENT_BUFFER_DEFAULT 64
#define EVENT_BUFFER_MAX 1024

EXPORT struct gpiod_edge_event_buffer *
gpiod_edge_event_buffer_new(size_t capacity)
{
	struct gpiod_edge_event_buffer *b;

	if (capacity == 0) {
		capacity = EVENT_BUFFER_DEFAULT;
	} else if (capacity > EVENT_BUFFER_MAX) {
		capacity = EVENT_BUFFER_MAX;
	}
	b = calloc(1, sizeof(*b));
	if (b == NULL) {
		errno = ENOMEM;
		return NULL;
	}
	b->events = calloc(capacity, sizeof(*b->events));
	b->raw_events = calloc(capacity, sizeof(*b->raw_events));
	if (b->events == NULL || b->raw_events == NULL) {
		gpiod_edge_event_buffer_free(b);
		errno = ENOMEM;
		return NULL;
	}
	b->capacity = capacity;
	return b;
}

EXPORT size_t
gpiod_edge_event_buffer_get_capacity(struct gpiod_edge_event_buffer *buffer)
{
	return buffer->capacity;
}

EXPORT void
gpiod_edge_event_buffer_free(struct gpiod_edge_event_buffer *buffer)
{
	if (buffer != NULL) {
		free(buffer->raw_events);
		free(buffer->events);
		free(buffer);
	}
}

EXPORT struct gpiod_edge_event *
gpiod_edge_event_buffer_get_event(struct gpiod_edge_event_buffer *buffer, unsigned long index)
{
	if (index >= buffer->num) {
		errno = EINVAL;
		return NULL;
	}
	return &buffer->events[index];
}

EXPORT size_t
gpiod_edge_event_buffer_get_num_events(struct gpiod_edge_event_buffer *buffer)
{
	return buffer->num;
}
