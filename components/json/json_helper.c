/**
 * @file json_helper.c
 * @brief Simple JSON Helper Implementation
 */

#include "json_helper.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

/*******************************************************************************
 * JSON Builder Functions
 ******************************************************************************/

void json_init(json_builder_t *builder, char *buffer, size_t size)
{
    builder->buffer = buffer;
    builder->size = size;
    builder->pos = 0;
    builder->error = false;
    if (size > 0) {
        buffer[0] = '\0';
    }
}

static void json_append(json_builder_t *builder, const char *str)
{
    if (builder->error) return;
    
    size_t len = strlen(str);
    if (builder->pos + len >= builder->size) {
        builder->error = true;
        return;
    }
    
    strcpy(builder->buffer + builder->pos, str);
    builder->pos += len;
}

static void json_append_char(json_builder_t *builder, char c)
{
    if (builder->error) return;
    
    if (builder->pos + 1 >= builder->size) {
        builder->error = true;
        return;
    }
    
    builder->buffer[builder->pos++] = c;
    builder->buffer[builder->pos] = '\0';
}

void json_object_start(json_builder_t *builder)
{
    json_append_char(builder, '{');
}

void json_object_end(json_builder_t *builder)
{
    /* Remove trailing comma if present */
    if (builder->pos > 0 && builder->buffer[builder->pos - 1] == ',') {
        builder->pos--;
    }
    json_append_char(builder, '}');
}

void json_array_start(json_builder_t *builder)
{
    json_append_char(builder, '[');
}

void json_array_end(json_builder_t *builder)
{
    /* Remove trailing comma if present */
    if (builder->pos > 0 && builder->buffer[builder->pos - 1] == ',') {
        builder->pos--;
    }
    json_append_char(builder, ']');
}

void json_add_string(json_builder_t *builder, const char *key, const char *value)
{
    json_append_char(builder, '"');
    json_append(builder, key);
    json_append(builder, "\":\"");
    
    /* Escape special characters in value */
    for (const char *p = value; *p; p++) {
        switch (*p) {
            case '"':  json_append(builder, "\\\""); break;
            case '\\': json_append(builder, "\\\\"); break;
            case '\n': json_append(builder, "\\n"); break;
            case '\r': json_append(builder, "\\r"); break;
            case '\t': json_append(builder, "\\t"); break;
            default:   json_append_char(builder, *p); break;
        }
    }
    
    json_append(builder, "\",");
}

void json_add_int(json_builder_t *builder, const char *key, int value)
{
    char num[32];
    snprintf(num, sizeof(num), "%d", value);
    
    json_append_char(builder, '"');
    json_append(builder, key);
    json_append(builder, "\":");
    json_append(builder, num);
    json_append_char(builder, ',');
}

void json_add_uint(json_builder_t *builder, const char *key, unsigned int value)
{
    char num[32];
    snprintf(num, sizeof(num), "%u", value);
    
    json_append_char(builder, '"');
    json_append(builder, key);
    json_append(builder, "\":");
    json_append(builder, num);
    json_append_char(builder, ',');
}

void json_add_bool(json_builder_t *builder, const char *key, bool value)
{
    json_append_char(builder, '"');
    json_append(builder, key);
    json_append(builder, "\":");
    json_append(builder, value ? "true" : "false");
    json_append_char(builder, ',');
}

void json_add_key(json_builder_t *builder, const char *key)
{
    json_append_char(builder, '"');
    json_append(builder, key);
    json_append(builder, "\":");
}

void json_comma(json_builder_t *builder)
{
    json_append_char(builder, ',');
}

const char* json_get_string(json_builder_t *builder)
{
    return builder->buffer;
}

size_t json_get_length(json_builder_t *builder)
{
    return builder->pos;
}

bool json_has_error(json_builder_t *builder)
{
    return builder->error;
}

/*******************************************************************************
 * Simple JSON Parser Functions
 ******************************************************************************/

bool json_get_string_value(const char *json, const char *key, char *value, size_t value_size)
{
    if (json == NULL || key == NULL || value == NULL || value_size == 0) {
        return false;
    }

    /* Build search pattern: "key":" */
    char pattern[64];
    snprintf(pattern, sizeof(pattern), "\"%s\":", key);
    
    const char *pos = strstr(json, pattern);
    if (pos == NULL) {
        return false;
    }
    
    /* Move past the pattern */
    pos += strlen(pattern);
    
    /* Skip whitespace */
    while (*pos && isspace((unsigned char)*pos)) pos++;
    
    /* Check for string value */
    if (*pos != '"') {
        return false;
    }
    pos++;  /* Skip opening quote */
    
    /* Copy value until closing quote */
    size_t i = 0;
    while (*pos && *pos != '"' && i < value_size - 1) {
        if (*pos == '\\' && *(pos + 1)) {
            pos++;  /* Skip escape character */
            switch (*pos) {
                case 'n': value[i++] = '\n'; break;
                case 'r': value[i++] = '\r'; break;
                case 't': value[i++] = '\t'; break;
                default:  value[i++] = *pos; break;
            }
        } else {
            value[i++] = *pos;
        }
        pos++;
    }
    value[i] = '\0';
    
    return true;
}

bool json_get_int_value(const char *json, const char *key, int *value)
{
    if (json == NULL || key == NULL || value == NULL) {
        return false;
    }

    /* Build search pattern: "key": */
    char pattern[64];
    snprintf(pattern, sizeof(pattern), "\"%s\":", key);
    
    const char *pos = strstr(json, pattern);
    if (pos == NULL) {
        return false;
    }
    
    /* Move past the pattern */
    pos += strlen(pattern);
    
    /* Skip whitespace */
    while (*pos && isspace((unsigned char)*pos)) pos++;
    
    /* Parse integer */
    char *end;
    long val = strtol(pos, &end, 10);
    if (end == pos) {
        return false;
    }
    
    *value = (int)val;
    return true;
}
