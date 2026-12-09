#pragma once

#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>

#define SERVICE_JSON_BUF_SIZE   (128U)

ssize_t get_temp(char *buf);
ssize_t get_humidity(char *buf);
ssize_t get_pressure(char *buf);
ssize_t get_acceleration(char *buf);
ssize_t get_gyroscope(char *buf);
ssize_t get_magnetometer(char *buf);
ssize_t get_proximity(char *buf);
ssize_t get_light(char *buf);
ssize_t get_voltage(char *buf);
ssize_t get_button(char *buf);

ssize_t get_led_rgb(char *buf);
int set_led_rgb(const uint8_t *payload, size_t len);    /* payload: "255,0,0" */
ssize_t get_led_red(char *buf);
int set_led_red(const uint8_t *payload, size_t len);    /* payload: "1" or "0" */
ssize_t get_led_blue(char *buf);
int set_led_blue(const uint8_t *payload, size_t len);   /* payload: "1" or "0" */

ssize_t list_devices(char *buf, size_t len);    /* [{"id":0,"type":"...","name":"..."},...] */
ssize_t get_device(unsigned id, char *buf);
int set_device(unsigned id, const uint8_t *payload, size_t len);  /* payload: 1 to 3 ints */
