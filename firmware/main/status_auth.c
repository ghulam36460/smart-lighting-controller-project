#include "status_auth.h"

#include <stddef.h>
#include <string.h>

enum { STATUS_TOKEN_MIN_LENGTH = 16, STATUS_TOKEN_MAX_LENGTH = 64 };

bool status_authorization_valid(const char *header, const char *expected_token)
{
    static const char prefix[] = "Bearer ";
    if (header == NULL || expected_token == NULL || strncmp(header, prefix, sizeof(prefix) - 1) != 0) {
        return false;
    }

    const char *provided = header + sizeof(prefix) - 1;
    const size_t expected_length = strlen(expected_token);
    const size_t provided_length = strlen(provided);
    if (expected_length < STATUS_TOKEN_MIN_LENGTH || expected_length > STATUS_TOKEN_MAX_LENGTH ||
        provided_length > STATUS_TOKEN_MAX_LENGTH) {
        return false;
    }

    // Compare a fixed number of bytes so a matching prefix does not reveal how
    // many token characters matched before the first difference.
    unsigned difference = (unsigned)(expected_length ^ provided_length);
    for (size_t i = 0; i < STATUS_TOKEN_MAX_LENGTH; ++i) {
        const unsigned char expected = i < expected_length ? (unsigned char)expected_token[i] : 0;
        const unsigned char actual = i < provided_length ? (unsigned char)provided[i] : 0;
        difference |= (unsigned)(expected ^ actual);
    }
    return difference == 0;
}
