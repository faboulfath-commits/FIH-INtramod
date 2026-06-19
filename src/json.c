#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "json.h"

char *json_extract_string(const char *json, const char *key) {
    if (!json || !key) {
        return NULL;
    }
    const char *pos = strstr(json, key);
    if (!pos) {
        return NULL;
    }
    pos = strchr(pos, ':');
    if (!pos) {
        return NULL;
    }
    pos = strchr(pos, '"');
    if (!pos) {
        return NULL;
    }
    pos++;
    const char *end = pos;
    while (*end && *end != '"') {
        if (*end == '\\' && *(end + 1) != '\0') {
            end += 2;
        } else {
            end++;
        }
    }
    size_t len = end - pos;
    char *value = malloc(len + 1);
    if (!value) {
        return NULL;
    }
    size_t j = 0;
    for (const char *p = pos; p < end; ++p) {
        if (*p == '\\' && (p + 1) < end) {
            p++;
            switch (*p) {
                case 'n': value[j++] = '\n'; break;
                case 't': value[j++] = '\t'; break;
                case 'r': value[j++] = '\r'; break;
                default: value[j++] = *p; break;
            }
        } else {
            value[j++] = *p;
        }
    }
    value[j] = '\0';
    return value;
}

char *json_escape_string(const char *text) {
    if (!text) return NULL;
    size_t length = strlen(text);
    size_t capacity = length * 2 + 1;
    char *escaped = malloc(capacity);
    if (!escaped) return NULL;
    char *out = escaped;
    for (size_t i = 0; i < length; i++) {
        switch (text[i]) {
            case '"': *out++ = '\\'; *out++ = '"'; break;
            case '\\': *out++ = '\\'; *out++ = '\\'; break;
            case '\n': *out++ = '\\'; *out++ = 'n'; break;
            case '\r': *out++ = '\\'; *out++ = 'r'; break;
            case '\t': *out++ = '\\'; *out++ = 't'; break;
            default: *out++ = text[i]; break;
        }
    }
    *out = '\0';
    return escaped;
}
