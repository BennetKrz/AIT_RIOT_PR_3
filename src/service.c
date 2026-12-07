#pragma once

#include "board.h"
#include "saul_reg.h"
#include "ztimer.h"

#include "service.h"

ssize_t get_temp(char* buf)
{
    saul_reg_t *temperature_sensor = saul_reg_find_type(SAUL_SENSE_TEMP);
    phydat_t temperature;
    int dimension = saul_reg_read(temperature_sensor, &temperature);

    ssize_t len = phydat_to_json(&temperature, dimension, buf);
    return len;
}

ssize_t get_humidity(char* buf) {
    saul_reg_t *humidity_sensor = saul_reg_find_type(SAUL_SENSE_HUM);
    phydat_t humidity;
    int dimension = saul_reg_read(humidity_sensor, &humidity);

    ssize_t len = phydat_to_json(&humidity, dimension, buf);
    return len;
}

ssize_t get_pressure(char* buf) {
    saul_reg_t *pressure_sensor = saul_reg_find_type(SAUL_SENSE_PRESS);
    phydat_t pressure;
    int dimension = saul_reg_read(pressure_sensor, &pressure);

    ssize_t len = phydat_to_json(&pressure, dimension, buf);
    return len;
}

ssize_t get_acceleration(char* buf) {
    saul_reg_t *acceleration_sensor = saul_reg_find_type(SAUL_SENSE_ACCEL);
    phydat_t acceleration;
    int dimension = saul_reg_read(acceleration_sensor, &acceleration);

    ssize_t len = phydat_to_json(&acceleration, dimension, buf);
    return len;
}

ssize_t get_gyroscope(char* buf) {
    saul_reg_t *gyroscope_sensor = saul_reg_find_type(SAUL_SENSE_GYRO);
    phydat_t gyroscope;
    int dimension = saul_reg_read(gyroscope_sensor, &gyroscope);

    ssize_t len = phydat_to_json(&gyroscope, dimension, buf);
    return len;
}

ssize_t get_magnetometer(char* buf) {
    saul_reg_t *magnetometer_sensor = saul_reg_find_type(SAUL_SENSE_MAG);
    phydat_t magnetometer;
    int dimension = saul_reg_read(magnetometer_sensor, &magnetometer);

    ssize_t len = phydat_to_json(&magnetometer, dimension, buf);
    return len;
}

ssize_t get_proximity(char* buf) {
    saul_reg_t *proximity_sensor = saul_reg_find_type(SAUL_SENSE_PROXIMITY);
    phydat_t proximity;
    int dimension = saul_reg_read(proximity_sensor, &proximity);

    ssize_t len = phydat_to_json(&proximity, dimension, buf);
    return len;
}

ssize_t get_light(char* buf) {
    saul_reg_t *light_sensor = saul_reg_find_type(SAUL_SENSE_LIGHT);
    phydat_t light;
    int dimension = saul_reg_read(light_sensor, &light);

    ssize_t len = phydat_to_json(&light, dimension, buf);
    return len;
}

ssize_t get_voltage(char* buf) {
    saul_reg_t *voltage_sensor = saul_reg_find_type(SAUL_SENSE_VOLTAGE);
    phydat_t voltage;
    int dimension = saul_reg_read(voltage_sensor, &voltage);

    ssize_t len = phydat_to_json(&voltage, dimension, buf);
    return len;
}

ssize_t get_button(char* buf) {
    saul_reg_t *button_sensor = saul_reg_find_type(SAUL_SENSE_BTN);
    phydat_t button;
    int dimension = saul_reg_read(button_sensor, &button);

    ssize_t len = phydat_to_json(&button, dimension, buf);
    return len;
}