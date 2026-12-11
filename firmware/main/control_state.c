#include "control_state.h"

#include <stddef.h>

void light_control_report(light_control_state *state, uint8_t radar_mode, uint64_t now_ms)
{
    if (state == NULL || radar_mode > 3) {
        return;
    }

    state->known = true;
    state->sensor_valid = true;
    state->reported_occupied = radar_mode != 0;
    state->last_report_ms = now_ms;

    if (state->reported_occupied) {
        state->desired_on = true;
        state->last_occupied_ms = now_ms;
    }
}

void light_control_tick(light_control_state *state, uint64_t now_ms)
{
    if (state == NULL) {
        return;
    }

    state->sensor_valid = state->known && now_ms >= state->last_report_ms &&
                          now_ms - state->last_report_ms < LIGHT_SENSOR_STALE_MS;
    if ((!state->sensor_valid || !state->reported_occupied) &&
        now_ms >= state->last_occupied_ms &&
        now_ms - state->last_occupied_ms >= LIGHT_OFF_DELAY_MS) {
        state->desired_on = false;
    }
}

void light_control_set_connected(light_control_state *state, bool connected)
{
    if (state == NULL) {
        return;
    }

    if (connected && !state->connected) {
        // Resend the current desired state after every Wi-Fi reconnection.
        state->delivered_known = false;
    }
    state->connected = connected;
}

bool light_control_delivery_pending(const light_control_state *state, bool *desired_on)
{
    if (state == NULL || desired_on == NULL || !state->connected || !state->known) {
        return false;
    }

    *desired_on = state->desired_on;
    return !state->delivered_known || state->delivered_on != state->desired_on;
}

void light_control_record_delivery(light_control_state *state, bool desired_on, bool succeeded)
{
    if (state != NULL && succeeded) {
        state->delivered_known = true;
        state->delivered_on = desired_on;
    }
}
