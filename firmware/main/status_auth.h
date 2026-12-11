#pragma once

#include <stdbool.h>

// Checks an HTTP Authorization value against a 16-64 character bearer token.
bool status_authorization_valid(const char *header, const char *expected_token);
