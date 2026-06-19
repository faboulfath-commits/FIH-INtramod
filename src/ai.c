#include <curl/curl.h>
#include <ctype.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "ai.h"
#include "json.h"

struct memory_chunk {
    char *data;
    size_t size;
};

static size_t write_callback(void *contents, size_t size, size_t nmemb, void *userp) {
    size_t total = size * nmemb;
    struct memory_chunk *writer = (struct memory_chunk *)userp;
    char *ptr = realloc(writer->data, writer->size + total + 1);
    if (!ptr) {
        return 0;
    }
    writer->data = ptr;
    memcpy(writer->data + writer->size, contents, total);
    writer->size += total;
    writer->data[writer->size] = '\0';
    return total;
}

static int ai_is_json_object(const char *text) {
    if (!text) {
        return 0;
    }
    while (*text && isspace((unsigned char)*text)) {
        text++;
    }
    return *text == '{';
}

static char *ai_wrap_text_response(const char *text) {
    char *escaped = json_escape_string(text ? text : "");
    if (!escaped) {
        return NULL;
    }

    size_t buffer_size = 128 + strlen(escaped);
    char *output = malloc(buffer_size);
    if (!output) {
        free(escaped);
        return NULL;
    }

    snprintf(output, buffer_size,
        "{\"message\":\"%s\",\"risk\":\"Inconnu\",\"recommendation\":\"%s\"}",
        escaped,
        escaped);
    free(escaped);
    return output;
}

static char *ai_local_fallback(const char *student_name, double grade, int absences, const char *subject_status, double unpaid_balance) {
    (void)student_name;
    (void)subject_status;
    (void)unpaid_balance;
    const char *risk = (grade < 10.0 || absences > 4) ? "Élevé" : "Modéré";
    const char *advice = NULL;

    if (grade < 10.0) {
        advice = "Besoin urgent de tutorat et d'un plan de consolidation. Encourager la remise des devoirs et la présence aux séances de rattrapage.";
    } else if (subject_status[0] != '\0' && strcmp(subject_status, "Rattrapage") == 0) {
        advice = "Suivre le système de rattrapage avec un mentor et prioriser les modules critiques pour valider le semestre.";
    } else {
        advice = "Continuer le rythme actuel, surveiller les absences et garder un suivi personnalisé avec le responsable pédagogique.";
    }

    size_t buffer_size = 512 + strlen(advice) + strlen(risk);
    char *output = malloc(buffer_size);
    if (!output) {
        return NULL;
    }

    snprintf(output, buffer_size,
        "{\"message\":\"%s\",\"risk\":\"%s\",\"recommendation\":\"%s\"}",
        advice,
        risk,
        advice);

    return output;
}

char *ai_evaluate_student(const char *student_name, double grade, int absences, const char *subject_status, double unpaid_balance) {
    const char *api_key = getenv("AI_API_KEY");
    const char *api_url = getenv("AI_API_URL");
    if (!api_key || !api_url) {
        fprintf(stderr, "Erreur IA : AI_API_KEY ou AI_API_URL non défini\n");
        return ai_local_fallback(student_name, grade, absences, subject_status, unpaid_balance);
    }

    CURL *curl = curl_easy_init();
    if (!curl) {
        fprintf(stderr, "Impossible d'initialiser libcurl\n");
        return ai_local_fallback(student_name, grade, absences, subject_status, unpaid_balance);
    }

    struct memory_chunk response = { .data = malloc(1), .size = 0 };
    if (!response.data) {
        curl_easy_cleanup(curl);
        return ai_local_fallback(student_name, grade, absences, subject_status, unpaid_balance);
    }

    char *escaped_name = json_escape_string(student_name);
    char *escaped_status = json_escape_string(subject_status);
    if (!escaped_name || !escaped_status) {
        free(response.data);
        curl_easy_cleanup(curl);
        free(escaped_name);
        free(escaped_status);
        return ai_local_fallback(student_name, grade, absences, subject_status, unpaid_balance);
    }

    size_t payload_capacity = 512 + strlen(escaped_name) + strlen(escaped_status);
    char *payload = malloc(payload_capacity);
    if (!payload) {
        free(response.data);
        curl_easy_cleanup(curl);
        free(escaped_name);
        free(escaped_status);
        return ai_local_fallback(student_name, grade, absences, subject_status, unpaid_balance);
    }

    snprintf(payload, payload_capacity,
        "{\"student_name\":\"%s\",\"grade\":%.2f,\"absences\":%d,\"subject_status\":\"%s\",\"unpaid_balance\":%.2f}",
        escaped_name,
        grade,
        absences,
        escaped_status,
        unpaid_balance);

    free(escaped_name);
    free(escaped_status);

    struct curl_slist *headers = NULL;
    headers = curl_slist_append(headers, "Content-Type: application/json");
    char auth_header[512];
    snprintf(auth_header, sizeof(auth_header), "Authorization: Bearer %s", api_key);
    headers = curl_slist_append(headers, auth_header);

    curl_easy_setopt(curl, CURLOPT_URL, api_url);
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, payload);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, (long)strlen(payload));
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);

    CURLcode res = curl_easy_perform(curl);
    free(payload);
    if (res != CURLE_OK) {
        fprintf(stderr, "Erreur curl: %s\n", curl_easy_strerror(res));
        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);
        free(response.data);
        return ai_local_fallback(student_name, grade, absences, subject_status, unpaid_balance);
    }

    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);
    if (response.size == 0 || response.data == NULL) {
        free(response.data);
        return ai_local_fallback(student_name, grade, absences, subject_status, unpaid_balance);
    }

    if (!ai_is_json_object(response.data)) {
        char *normalized = ai_wrap_text_response(response.data);
        free(response.data);
        if (normalized) {
            return normalized;
        }
        return ai_local_fallback(student_name, grade, absences, subject_status, unpaid_balance);
    }

    return response.data;
}
