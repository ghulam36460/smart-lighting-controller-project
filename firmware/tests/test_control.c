#include "control_state.h"
#include "status_auth.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_presence_hold_and_timeout(void)
{
    light_control_state state = {0};
    light_control_tick(&state, 40000);
    assert(!state.known && !state.desired_on);

    light_control_report(&state, 2, 100000);
    light_control_tick(&state, 101999);
    assert(state.known && state.sensor_valid && state.reported_occupied && state.desired_on);

    light_control_tick(&state, 102000);
    assert(!state.sensor_valid && state.desired_on);
    light_control_tick(&state, 129999);
    assert(state.desired_on);
    light_control_tick(&state, 130000);
    assert(!state.desired_on);

    light_control_report(&state, 1, 200000);
    light_control_report(&state, 0, 201000);
    light_control_tick(&state, 202999);
    assert(state.desired_on && state.sensor_valid && !state.reported_occupied);
    light_control_tick(&state, 203000);
    assert(state.desired_on && !state.sensor_valid);
    light_control_tick(&state, 229999);
    assert(state.desired_on);
    light_control_tick(&state, 230000);
    assert(!state.desired_on);
}

static void test_all_radar_presence_modes(void)
{
    for (uint8_t mode = 1; mode <= 3; ++mode) {
        light_control_state state = {0};
        light_control_report(&state, mode, 500);
        assert(state.desired_on && state.reported_occupied);
    }
}

static void test_delivery_retry_and_reconnect(void)
{
    light_control_state state = {0};
    bool desired = true;
    light_control_report(&state, 1, 1000);
    assert(!light_control_delivery_pending(&state, &desired));

    light_control_set_connected(&state, true);
    assert(light_control_delivery_pending(&state, &desired) && desired);
    light_control_record_delivery(&state, desired, false);
    assert(light_control_delivery_pending(&state, &desired) && desired);

    light_control_record_delivery(&state, desired, true);
    assert(!light_control_delivery_pending(&state, &desired));
    light_control_set_connected(&state, false);
    light_control_set_connected(&state, true);
    assert(light_control_delivery_pending(&state, &desired) && desired);
}

static void test_status_bearer_token(void)
{
    static const char token[] = "0123456789abcdef0123456789abcdef";
    assert(status_authorization_valid("Bearer 0123456789abcdef0123456789abcdef", token));
    assert(!status_authorization_valid(NULL, token));
    assert(!status_authorization_valid("", token));
    assert(!status_authorization_valid("Basic 0123456789abcdef0123456789abcdef", token));
    assert(!status_authorization_valid("Bearer 0123456789abcdef0123456789abcX", token));
    assert(!status_authorization_valid("Bearer short", token));
    assert(!status_authorization_valid("Bearer 0123456789abcdef0123456789abcdefextra", token));
    assert(!status_authorization_valid("Bearer 0123456789abcdef", "short"));
}

int main(void)
{
    test_presence_hold_and_timeout();
    test_all_radar_presence_modes();
    test_delivery_retry_and_reconnect();
    test_status_bearer_token();
    puts("PASS: presence hold/staleness, radar modes, delivery retry/reconnect, and status token authorization.");
    return 0;
}
