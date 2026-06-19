#ifndef JSON_H
#define JSON_H

char *json_extract_string(const char *json, const char *key);
char *json_escape_string(const char *text);

#endif // JSON_H
