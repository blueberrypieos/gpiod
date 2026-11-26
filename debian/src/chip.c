/*
 * SPDX-License-Identifier: BSD-2-Clause
 * Copyright (c) 2026 The Blueberry Pie OS Authors
 */

#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include "internal.h"

EXPORT struct gpiod_chip *
gpiod_chip_open(const char *path)
{
	struct gpiod_chip *chip;
	struct pie_gpio_chip *gpio;
	int err;

	gpio = pie_gpio_chip_open(path);
	if (gpio == NULL) {
		return NULL;
	}
	chip = calloc(1, sizeof(*chip));
	if (chip == NULL) {
		pie_gpio_chip_close(gpio);
		errno = ENOMEM;
		return NULL;
	}
	chip->gpio = gpio;
	chip->path = strdup(path);
	if (chip->path == NULL) {
		err = errno;
		gpiod_chip_close(chip);
		errno = err;
		return NULL;
	}
	return chip;
}

EXPORT void
gpiod_chip_close(struct gpiod_chip *chip)
{
	int err = errno;

	if (chip != NULL) {
		pie_gpio_chip_close(chip->gpio);
		free(chip->path);
		free(chip);
	}
	errno = err;
}

EXPORT struct gpiod_chip_info *
gpiod_chip_get_info(struct gpiod_chip *chip)
{
	struct gpiod_chip_info *info = calloc(1, sizeof(*info));

	if (info == NULL) {
		errno = ENOMEM;
		return NULL;
	}
	info->label = strdup(pie_gpio_chip_label(chip->gpio));
	if (info->label == NULL) {
		free(info);
		errno = ENOMEM;
		return NULL;
	}
	strlcpy(info->name, pie_gpio_chip_name(chip->gpio), sizeof(info->name));
	info->num_lines = pie_gpio_chip_num_lines(chip->gpio);
	return info;
}

EXPORT const char *
gpiod_chip_get_path(struct gpiod_chip *chip)
{
	return chip->path;
}

static struct gpiod_line_info *
line_info_call(struct gpiod_chip *chip, unsigned int offset, bool watch)
{
	struct gpiod_line_info *info = malloc(sizeof(*info));
	int rc, err;

	if (info == NULL) {
		errno = ENOMEM;
		return NULL;
	}
	rc = watch ? pie_gpio_chip_watch_line(chip->gpio, offset, &info->info) :
	    pie_gpio_chip_line_info(chip->gpio, offset, &info->info);
	if (rc < 0) {
		err = errno;
		free(info);
		errno = err;
		return NULL;
	}
	return info;
}

EXPORT struct gpiod_line_info *
gpiod_chip_get_line_info(struct gpiod_chip *chip, unsigned int offset)
{
	return line_info_call(chip, offset, false);
}

EXPORT struct gpiod_line_info *
gpiod_chip_watch_line_info(struct gpiod_chip *chip, unsigned int offset)
{
	return line_info_call(chip, offset, true);
}

EXPORT int
gpiod_chip_unwatch_line_info(struct gpiod_chip *chip, unsigned int offset)
{
	return pie_gpio_chip_unwatch_line(chip->gpio, offset);
}

EXPORT int
gpiod_chip_get_fd(struct gpiod_chip *chip)
{
	return pie_gpio_chip_fd(chip->gpio);
}

EXPORT int
gpiod_chip_wait_info_event(struct gpiod_chip *chip, int64_t timeout_ns)
{
	return pie_gpio_chip_wait_info_event(chip->gpio, timeout_ns);
}

EXPORT struct gpiod_info_event *
gpiod_chip_read_info_event(struct gpiod_chip *chip)
{
	struct gpiod_info_event *event = malloc(sizeof(*event));
	struct pie_gpio_info_event raw;
	int err;

	if (event == NULL) {
		errno = ENOMEM;
		return NULL;
	}
	if (pie_gpio_chip_read_info_event(chip->gpio, &raw) < 0) {
		err = errno;
		free(event);
		errno = err;
		return NULL;
	}
	event->type = (enum gpiod_info_event_type)raw.type;
	event->timestamp = raw.timestamp_ns;
	event->info.info = raw.info;
	return event;
}

EXPORT int
gpiod_chip_get_line_offset_from_name(struct gpiod_chip *chip, const char *name)
{
	return pie_gpio_chip_line_offset(chip->gpio, name);
}

EXPORT bool
gpiod_is_gpiochip_device(const char *path)
{
	struct pie_gpio_chip *gpio = pie_gpio_chip_open(path);

	if (gpio == NULL) {
		return false;
	}
	pie_gpio_chip_close(gpio);
	return true;
}

EXPORT const char *
gpiod_api_version(void)
{
	return GPIOD_API_VERSION_STR;
}

EXPORT void
gpiod_chip_info_free(struct gpiod_chip_info *info)
{
	if (info != NULL) {
		free(info->label);
		free(info);
	}
}

EXPORT const char *
gpiod_chip_info_get_name(struct gpiod_chip_info *info)
{
	return info->name;
}

EXPORT const char *
gpiod_chip_info_get_label(struct gpiod_chip_info *info)
{
	return info->label;
}

EXPORT size_t
gpiod_chip_info_get_num_lines(struct gpiod_chip_info *info)
{
	return info->num_lines;
}
