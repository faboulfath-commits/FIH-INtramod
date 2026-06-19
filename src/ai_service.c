#include "ai_service.h"
#include <curl/curl.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>

struct memory_chunk {
    char *data;
    size_t size;
};

static size_t write_callback(void *contents, size_t size, size_t nmemb, void *userp) {
    size_t total_size = size * nmemb;
    struct memory_chunk *chunk = (struct memory_chunk *)userp;
    char *ptr = realloc(chunk->data, chunk->size + total_size + 1);
    if (!ptr) {
        return 0;
    }
    chunk->data = ptr;
    memcpy(chunk->data + chunk->size, contents, total_size);
    chunk->size += total_size;
    chunk->data[chunk->size] = '\0';
    return total_size;
}

static char *escape_json(const char *value) {
    if (!value) {
        value = "";
    }

    size_t capacity = strlen(value) * 6 + 1;
    char *escaped = malloc(capacity);
    if (!escaped) {
        return NULL;
    }

    char *dst = escaped;
    for (const unsigned char *src = (const unsigned char *)value; *src; src++) {
        switch (*src) {
            case '"': *dst++ = '\\'; *dst++ = '"'; break;
            case '\\': *dst++ = '\\'; *dst++ = '\\'; break;
            case '\b': *dst++ = '\\'; *dst++ = 'b'; break;
            case '\f': *dst++ = '\\'; *dst++ = 'f'; break;
            case '\n': *dst++ = '\\'; *dst++ = 'n'; break;
            case '\r': *dst++ = '\\'; *dst++ = 'r'; break;
            case '\t': *dst++ = '\\'; *dst++ = 't'; break;
            default:
                if (*src < 0x20) {
                    dst += sprintf(dst, "\\u%04x", *src);
                } else {
                    *dst++ = *src;
                }
        }
    }
    *dst = '\0';
    return escaped;
}

static char *build_local_advice(const Student *student) {
    const char *risk = (student->grade < 10.0 || student->absences > 4) ? "Élevé" : "Modéré";
    const char *recommendation;

    if (student->grade < 10.0) {
        recommendation = "Besoin urgent de tutorat. Prioriser les corrections et assister aux séances de rattrapage.";
    } else if (student->absences > 4) {
        recommendation = "Réduire les absences immédiatement et contacter le conseiller pédagogique pour un suivi personnalisé.";
    } else {
        recommendation = "Maintenir le rythme actuel, suivre le planning et réviser régulièrement pour valider les matières.";
    }

    char *escaped_message = escape_json(recommendation);
    char *escaped_risk = escape_json(risk);
    if (!escaped_message || !escaped_risk) {
        free(escaped_message);
        free(escaped_risk);
        return NULL;
    }

    size_t buffer_size = strlen(escaped_message) + strlen(escaped_risk) + 128;
    char *output = malloc(buffer_size);
    if (!output) {
        free(escaped_message);
        free(escaped_risk);
        return NULL;
    }

    snprintf(output, buffer_size,
             "{\"message\":\"%s\",\"risk\":\"%s\",\"recommendation\":\"%s\"}",
             escaped_message,
             escaped_risk,
             escaped_message);

    free(escaped_message);
    free(escaped_risk);
    return output;
}

char *fetch_pedagogical_advice(const Student *student) {
    const char *api_key = getenv("AI_API_KEY");
    const char *api_url = getenv("AI_API_URL");
    if (!api_key) {
        fprintf(stderr, "Erreur IA : AI_API_KEY non défini. Utilisation du fallback local.\n");
        return build_local_advice(student);
    }

    if (!api_url) {
        api_url = "https://example.com/v1/pedagogical";
    }

    CURL *curl = curl_easy_init();
    if (!curl) {
        fprintf(stderr, "Impossible d'initialiser libcurl.\n");
        return build_local_advice(student);
    }

    struct memory_chunk response = { .data = malloc(1), .size = 0 };
    if (!response.data) {
        curl_easy_cleanup(curl);
        return build_local_advice(student);
    }

    char *escaped_name = escape_json(student->name);
    char *escaped_subject_status = escape_json(student->subject_status);
    char *escaped_timetable = escape_json(student->timetable_hash);
    if (!escaped_name || !escaped_subject_status || !escaped_timetable) {
        free(escaped_name);
        free(escaped_subject_status);
        free(escaped_timetable);
        free(response.data);
        curl_easy_cleanup(curl);
        return build_local_advice(student);
    }

    size_t payload_size = strlen(escaped_name) + strlen(escaped_subject_status) + strlen(escaped_timetable) + 256;
    char *payload = malloc(payload_size);
    if (!payload) {
        free(escaped_name);
        free(escaped_subject_status);
        free(escaped_timetable);
        free(response.data);
        curl_easy_cleanup(curl);
        return build_local_advice(student);
    }

    snprintf(payload, payload_size,
             "{\"student_name\":\"%s\",\"grade\":%.2f,\"absences\":%d,\"subject_status\":\"%s\",\"unpaid_balance\":%.2f,\"timetable_hash\":\"%s\"}",
             escaped_name,
             student->grade,
             student->absences,
             escaped_subject_status,
             student->unpaid_balance,
             escaped_timetable);

    free(escaped_name);
    free(escaped_subject_status);
    free(escaped_timetable);

    struct curl_slist *headers = NULL;
    headers = curl_slist_append(headers, "Content-Type: application/json");
    char auth_header[256];
    snprintf(auth_header, sizeof(auth_header), "Authorization: Bearer %s", api_key);
    headers = curl_slist_append(headers, auth_header);

    curl_easy_setopt(curl, CURLOPT_URL, api_url);
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, payload);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, (long)strlen(payload));
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 15L);

    CURLcode res = curl_easy_perform(curl);
    free(payload);
    curl_slist_free_all(headers);

    if (res != CURLE_OK) {
        fprintf(stderr, "Erreur curl: %s\n", curl_easy_strerror(res));
        curl_easy_cleanup(curl);
        free(response.data);
        return build_local_advice(student);
    }

    curl_easy_cleanup(curl);
    if (response.size == 0 || response.data == NULL) {
        free(response.data);
        return build_local_advice(student);
    }

    return response.data;
}
