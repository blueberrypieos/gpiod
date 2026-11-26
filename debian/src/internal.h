/*
 * SPDX-License-Identifier: BSD-2-Clause
 * Copyright (c) 2026 The Blueberry Pie OS Authors
 */

#ifndef PIE_GPIOD_INTERNAL_H
#define PIE_GPIOD_INTERNAL_H

#include <gpiod.h>
#include <piegpio.h>

#define EXPORT __attribute__((visibility("default")))

struct gpiod_chip {
	char *path;
	struct pie_gpio_chip *gpio;
};

struct gpiod_chip_info {
	char name[PIE_GPIO_NAME_SIZE];
	char *label;
	size_t num_lines;
};

struct gpiod_line_info {
	struct pie_gpio_line_info info;
};

struct gpiod_info_event {
	enum gpiod_info_event_type type;
	uint64_t timestamp;
	struct gpiod_line_info info;
};

struct gpiod_line_settings {
	enum gpiod_line_direction direction;
	enum gpiod_line_edge edge;
	enum gpiod_line_bias bias;
	enum gpiod_line_drive drive;
	enum gpiod_line_clock clock;
	bool active_low;
	unsigned long debounce;
	enum gpiod_line_value output;
};

struct gpiod_line_config {
	size_t num;
	unsigned int offsets[PIE_GPIO_MAX_LINES];
	struct gpiod_line_settings settings[PIE_GPIO_MAX_LINES];
	size_t num_output_values;
	enum gpiod_line_value output_values[PIE_GPIO_MAX_LINES];
};

struct gpiod_request_config {
	char consumer[PIE_GPIO_NAME_SIZE];
	size_t event_buffer_size;
};

struct gpiod_line_request {
	struct pie_gpio_request *gpio;
	size_t num;
	unsigned int offsets[PIE_GPIO_MAX_LINES];
};

struct gpiod_edge_event {
	enum gpiod_edge_event_type type;
	uint64_t timestamp;
	unsigned int offset;
	unsigned long global_seqno;
	unsigned long line_seqno;
};

struct gpiod_edge_event_buffer {
	size_t capacity;
	size_t num;
	struct gpiod_edge_event *events;
	struct pie_gpio_edge_event *raw_events;
};

void settings_defaults(struct gpiod_line_settings *settings);
int settings_to_gpio(const struct gpiod_line_settings *settings,
    struct pie_gpio_line_settings *gpio);
int config_index(const struct gpiod_line_config *config, unsigned int offset);
void config_settings(const struct gpiod_line_config *config, size_t index,
    struct gpiod_line_settings *settings);

#endif
