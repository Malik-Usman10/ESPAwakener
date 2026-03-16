/**
 * @file json_helper.h
 * @brief Simple JSON Helper Functions
 * 
 * Lightweight JSON building utilities for embedded systems.
 * No external dependencies - just string manipulation.
 */

#ifndef JSON_HELPER_H
#define JSON_HELPER_H

#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief JSON builder context
 */
typedef struct {
    char *buffer;
    size_t size;
    size_t pos;
    bool error;
} json_builder_t;

/**
 * @brief Initialize JSON builder
 */
void json_init(json_builder_t *builder, char *buffer, size_t size);

/**
 * @brief Start JSON object
 */
void json_object_start(json_builder_t *builder);

/**
 * @brief End JSON object
 */
void json_object_end(json_builder_t *builder);

/**
 * @brief Start JSON array
 */
void json_array_start(json_builder_t *builder);

/**
 * @brief End JSON array
 */
void json_array_end(json_builder_t *builder);

/**
 * @brief Add string key-value pair
 */
void json_add_string(json_builder_t *builder, const char *key, const char *value);

/**
 * @brief Add integer key-value pair
 */
void json_add_int(json_builder_t *builder, const char *key, int value);

/**
 * @brief Add unsigned integer key-value pair
 */
void json_add_uint(json_builder_t *builder, const char *key, unsigned int value);

/**
 * @brief Add boolean key-value pair
 */
void json_add_bool(json_builder_t *builder, const char *key, bool value);

/**
 * @brief Add key for nested object/array
 */
void json_add_key(json_builder_t *builder, const char *key);

/**
 * @brief Add comma separator
 */
void json_comma(json_builder_t *builder);

/**
 * @brief Get resulting JSON string
 */
const char* json_get_string(json_builder_t *builder);

/**
 * @brief Get JSON string length
 */
size_t json_get_length(json_builder_t *builder);

/**
 * @brief Check if builder had errors
 */
bool json_has_error(json_builder_t *builder);

/*******************************************************************************
 * Simple JSON Parser (for request bodies)
 ******************************************************************************/

/**
 * @brief Extract string value from JSON
 * 
 * @param json JSON string
 * @param key Key to find
 * @param value Output buffer
 * @param value_size Size of output buffer
 * @return true if found, false otherwise
 */
bool json_get_string_value(const char *json, const char *key, char *value, size_t value_size);

/**
 * @brief Extract integer value from JSON
 * 
 * @param json JSON string
 * @param key Key to find
 * @param value Output value
 * @return true if found, false otherwise
 */
bool json_get_int_value(const char *json, const char *key, int *value);

#ifdef __cplusplus
}
#endif

#endif /* JSON_HELPER_H */
