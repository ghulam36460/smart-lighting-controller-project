#pragma once
#include <stdbool.h>
#include <stdint.h>
typedef struct { uint8_t b[23]; unsigned n; } radar_parser;
// Accept basic/normal reports only. state=0 none, 1 moving, 2 still, 3 both.
bool radar_feed(radar_parser *p, uint8_t byte, uint8_t *state);
