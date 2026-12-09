#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "phydat.h"
#include "saul.h"
#include "saul_reg.h"

#include "service.h"

// Save value. We found no way to read the current value.
static phydat_t _rgb = { .unit = UNIT_NONE };

static ssize_t _read_json(saul_reg_t *dev, char *buf)
{
    phydat_t data;
    int dim = saul_reg_read(dev, &data);
    if (dim <= 0) {
        return -ENODEV;
    }
    return phydat_to_json(&data, dim, buf) - 1;
}

/* Parses up to 3 comma separated integers, e.g. "1" or "255,0,0"
 *
 * Runs in the gcoap thread, which only has ~1 KiB of stack. sscanf() from
 * newlib needs far more than that and overflows the stack, so parse by hand
 * with strtol(). */
static int _parse(const uint8_t *payload, size_t len, phydat_t *data)
{
    char str[32];
    if ((len == 0) || (len >= sizeof(str))) {
        return -EINVAL;
    }
    memcpy(str, payload, len);
    str[len] = '\0';

    *data = (phydat_t){ .unit = UNIT_NONE };
    char *p = str;
    for (unsigned i = 0; i < PHYDAT_DIM; i++) {
        char *end;
        long v = strtol(p, &end, 10);
        if ((end == p) || (v < PHYDAT_MIN) || (v > PHYDAT_MAX)) {
            return -EINVAL;
        }
        data->val[i] = (int16_t)v;

        /* allow trailing whitespace, e.g. a newline from echo */
        while (isspace((unsigned char)*end)) {
            end++;
        }
        if (*end == '\0') {
            return 0;
        }
        if (*end != ',') {
            return -EINVAL;
        }
        p = end + 1;
    }
    return -EINVAL;     /* more than 3 values */
}

static int _write(saul_reg_t *dev, const uint8_t *payload, size_t len)
{
    phydat_t data;
    if (_parse(payload, len, &data) < 0) {
        return -EINVAL;
    }
    return saul_reg_write(dev, &data);
}

// Returns the n-th LED (SAUL_ACT_SWITCH): 0 = red, 1 = blue
static saul_reg_t *_find_led(unsigned n)
{
    for (saul_reg_t *dev = saul_reg; dev != NULL; dev = dev->next) {
        if (dev->driver->type == SAUL_ACT_SWITCH && n-- == 0) {
            return dev;
        }
    }
    return NULL;
}

ssize_t get_temp(char *buf)         { return _read_json(saul_reg_find_type(SAUL_SENSE_TEMP), buf); }
ssize_t get_humidity(char *buf)     { return _read_json(saul_reg_find_type(SAUL_SENSE_HUM), buf); }
ssize_t get_pressure(char *buf)     { return _read_json(saul_reg_find_type(SAUL_SENSE_PRESS), buf); }
ssize_t get_acceleration(char *buf) { return _read_json(saul_reg_find_type(SAUL_SENSE_ACCEL), buf); }
ssize_t get_gyroscope(char *buf)    { return _read_json(saul_reg_find_type(SAUL_SENSE_GYRO), buf); }
ssize_t get_magnetometer(char *buf) { return _read_json(saul_reg_find_type(SAUL_SENSE_MAG), buf); }
ssize_t get_proximity(char *buf)    { return _read_json(saul_reg_find_type(SAUL_SENSE_PROXIMITY), buf); }
ssize_t get_light(char *buf)        { return _read_json(saul_reg_find_type(SAUL_SENSE_LIGHT), buf); }
ssize_t get_voltage(char *buf)      { return _read_json(saul_reg_find_type(SAUL_SENSE_VOLTAGE), buf); }
ssize_t get_button(char *buf)       { return _read_json(saul_reg_find_type(SAUL_SENSE_BTN), buf); }

ssize_t get_led_rgb(char *buf)
{
    return phydat_to_json(&_rgb, 3, buf) - 1;
}

int set_led_rgb(const uint8_t *payload, size_t len)
{
    phydat_t color;
    if (_parse(payload, len, &color) < 0) {
        return -EINVAL;
    }
    int res = saul_reg_write(saul_reg_find_type(SAUL_ACT_LED_RGB), &color);

    // Success? -> Save
    if (res >= 0) {
        _rgb.val[0] = color.val[0];
        _rgb.val[1] = color.val[1];
        _rgb.val[2] = color.val[2];
    }
    return res;
}

ssize_t get_led_red(char *buf)                       { return _read_json(_find_led(0), buf); }
int set_led_red(const uint8_t *payload, size_t len)  { return _write(_find_led(0), payload, len); }
ssize_t get_led_blue(char *buf)                      { return _read_json(_find_led(1), buf); }
int set_led_blue(const uint8_t *payload, size_t len) { return _write(_find_led(1), payload, len); }

// Fallback
ssize_t list_devices(char *buf, size_t len)
{
    size_t pos = snprintf(buf, len, "[");
    unsigned id = 0;
    for (saul_reg_t *dev = saul_reg; dev != NULL && pos < len; dev = dev->next, id++) {
        pos += snprintf(buf + pos, len - pos, "%s{\"id\":%u,\"type\":\"%s\",\"name\":\"%s\"}",
                        id ? "," : "", id, saul_class_to_str(dev->driver->type), dev->name);
    }
    if (pos < len) {
        pos += snprintf(buf + pos, len - pos, "]");
    }
    return (pos < len) ? (ssize_t)pos : -ENOBUFS;
}

ssize_t get_device(unsigned id, char *buf)
{
    return _read_json(saul_reg_find_nth(id), buf);
}

int set_device(unsigned id, const uint8_t *payload, size_t len)
{
    return _write(saul_reg_find_nth(id), payload, len);
}
