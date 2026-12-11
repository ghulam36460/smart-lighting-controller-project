#pragma once

#include <stdbool.h>
#include <stdint.h>

enum {
    LIGHT_SENSOR_STALE_MS = 2000,
    LIGHT_OFF_DELAY_MS = 30000,
};

typedef struct {
    bool known;
    bool sensor_valid;
    bool reported_occupied;
    bool desired_on;
    bool delivered_known;
    bool delivered_on;
    bool connected;
    uint64_t last_report_ms;
    uint64_t last_occupied_ms;
} light_control_state;

void light_control_report(light_control_state *state, uint8_t radar_mode, uint64_t now_ms);
void light_control_tick(light_control_state *state, uint64_t now_ms);
void light_control_set_connected(light_control_state *state, bool connected);
bool light_control_delivery_pending(const light_control_state *state, bool *desired_on);
void light_control_record_delivery(light_control_state *state, bool desired_on, bool succeeded);
