// SPDX-License-Identifier: GPL-3.0-or-later
#define _POSIX_C_SOURCE 200809L
#include <synapse/core.h>

#include <ctype.h>
#include <errno.h>
#include <locale.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef SYNAPSE_SHORTCUTS_VERSION
#define SYNAPSE_SHORTCUTS_VERSION "0.1.0-alpha.1"
#endif
#ifndef SYNAPSE_SHORTCUTS_DATA_DEFAULT
#define SYNAPSE_SHORTCUTS_DATA_DEFAULT "/usr/share/synapse-shortcuts/defaults.tsv"
#endif

#define SHORTCUT_MAX_ITEMS 64U
#define SHORTCUT_MAX_DATA (64U * 1024U)
#define SHORTCUT_ID_MAX 63U
#define SHORTCUT_CATEGORY_MAX 31U
#define SHORTCUT_CHORD_MAX 63U
#define SHORTCUT_LABEL_MAX 127U
#define SHORTCUT_COMPAT_MAX 31U
#define SHORTCUT_QUERY_MAX 64U
#define SHORTCUT_ERROR_MAX 192U

typedef enum { FORMAT_TEXT = 0, FORMAT_JSON = 1 } output_format;
typedef enum { LOCALE_IT = 0, LOCALE_EN = 1 } presentation_locale;

typedef struct {
    char id[SHORTCUT_ID_MAX + 1U];
    char category[SHORTCUT_CATEGORY_MAX + 1U];
    char chord[SHORTCUT_CHORD_MAX + 1U];
    char binding[SHORTCUT_CHORD_MAX + 1U];
    char normalized[SHORTCUT_CHORD_MAX + 1U];
    char label_it[SHORTCUT_LABEL_MAX + 1U];
    char label_en[SHORTCUT_LABEL_MAX + 1U];
    char compatibility[SHORTCUT_COMPAT_MAX + 1U];
} shortcut_item;

typedef struct {
    shortcut_item items[SHORTCUT_MAX_ITEMS];
    size_t count;
} shortcut_catalog;

typedef struct {
    size_t first;
    size_t second;
} shortcut_conflict;

typedef struct {
    output_format format;
    presentation_locale locale;
    const char *query;
} cli_options;

static void usage(FILE *out) {
    fputs("Usage:\n"
          "  synapse-shortcuts list [--format text|json] [--locale it-IT|en-US] [--query TEXT]\n"
          "  synapse-shortcuts audit [--format text|json] [--locale it-IT|en-US]\n"
          "  synapse-shortcuts --version\n", out);
}

static bool string_equals(const char *left, const char *right) {
    return left && right && strcmp(left, right) == 0;
}

static presentation_locale environment_locale(void) {
    const char *value = getenv("LC_ALL");
    if (!value || !value[0]) value = getenv("LC_MESSAGES");
    if (!value || !value[0]) value = getenv("LANG");
    return value && (value[0] == 'i' || value[0] == 'I')
        && (value[1] == 't' || value[1] == 'T') ? LOCALE_IT : LOCALE_EN;
}

static bool parse_format(const char *value, output_format *format) {
    if (string_equals(value, "text")) *format = FORMAT_TEXT;
    else if (string_equals(value, "json")) *format = FORMAT_JSON;
    else return false;
    return true;
}

static bool parse_locale(const char *value, presentation_locale *locale) {
    if (string_equals(value, "it-IT")) *locale = LOCALE_IT;
    else if (string_equals(value, "en-US")) *locale = LOCALE_EN;
    else return false;
    return true;
}

static bool bounded_plain_text(const char *value, size_t maximum, bool allow_utf8) {
    if (!value || !value[0]) return false;
    size_t length = strlen(value);
    if (length > maximum) return false;
    const unsigned char *cursor = (const unsigned char *)value;
    const unsigned char *end = cursor + length;
    while (cursor < end) {
        size_t remaining = (size_t)(end - cursor);
        if (*cursor < 0x20U || *cursor == 0x7fU) return false;
        if (*cursor < 0x80U) {
            cursor++;
            continue;
        }
        if (!allow_utf8) return false;
        if (*cursor >= 0xc2U && *cursor <= 0xdfU) {
            if (remaining < 2U || cursor[1] < 0x80U || cursor[1] > 0xbfU) return false;
            cursor += 2;
        } else if (*cursor >= 0xe0U && *cursor <= 0xefU) {
            if (remaining < 3U) return false;
            unsigned char second = cursor[1], third = cursor[2];
            if (third < 0x80U || third > 0xbfU
                || second < 0x80U || second > 0xbfU
                || (*cursor == 0xe0U && second < 0xa0U)
                || (*cursor == 0xedU && second > 0x9fU)) return false;
            cursor += 3;
        } else if (*cursor >= 0xf0U && *cursor <= 0xf4U) {
            if (remaining < 4U) return false;
            unsigned char second = cursor[1], third = cursor[2], fourth = cursor[3];
            if (second < 0x80U || second > 0xbfU
                || third < 0x80U || third > 0xbfU
                || fourth < 0x80U || fourth > 0xbfU
                || (*cursor == 0xf0U && second < 0x90U)
                || (*cursor == 0xf4U && second > 0x8fU)) return false;
            cursor += 4;
        } else return false;
    }
    return true;
}

static bool identifier(const char *value, size_t maximum) {
    if (!bounded_plain_text(value, maximum, false)) return false;
    for (const unsigned char *cursor = (const unsigned char *)value; *cursor; cursor++)
        if (!(islower(*cursor) || isdigit(*cursor) || *cursor == '-' || *cursor == '.'))
            return false;
    return true;
}

static bool known_category(const char *value) {
    static const char *const values[] = {
        "navigation", "system", "applications", "window", "workspace", "style", "media"
    };
    for (size_t index = 0U; index < sizeof(values) / sizeof(values[0]); index++)
        if (string_equals(value, values[index])) return true;
    return false;
}

static bool known_compatibility(const char *value) {
    static const char *const values[] = {
        "same", "alternative", "synapse-semantic", "synapse-extension"
    };
    for (size_t index = 0U; index < sizeof(values) / sizeof(values[0]); index++)
        if (string_equals(value, values[index])) return true;
    return false;
}

static void uppercase_ascii(char *value) {
    for (; *value; value++) {
        unsigned char byte = (unsigned char)*value;
        if (byte >= 'a' && byte <= 'z') *value = (char)(byte - ('a' - 'A'));
    }
}

static bool append_component(char *output, size_t size, const char *component) {
    size_t used = strlen(output), length = strlen(component);
    if (used && used + 1U >= size) return false;
    if (used) output[used++] = '+';
    if (used + length >= size) return false;
    memcpy(output + used, component, length + 1U);
    return true;
}

static bool normalize_chord(const char *input, char *output, size_t size) {
    if (!bounded_plain_text(input, SHORTCUT_CHORD_MAX, false) || size == 0U) return false;
    char copy[SHORTCUT_CHORD_MAX + 1U];
    snprintf(copy, sizeof(copy), "%s", input);
    unsigned modifiers = 0U;
    char key[SHORTCUT_CHORD_MAX + 1U] = "";
    char *save = NULL;
    for (char *part = strtok_r(copy, "+", &save); part; part = strtok_r(NULL, "+", &save)) {
        part = synapse_trim(part);
        uppercase_ascii(part);
        if (!part[0]) return false;
        unsigned bit = 0U;
        if (strcmp(part, "SUPER") == 0) bit = 1U;
        else if (strcmp(part, "CTRL") == 0 || strcmp(part, "CONTROL") == 0) bit = 2U;
        else if (strcmp(part, "SHIFT") == 0) bit = 4U;
        else if (strcmp(part, "ALT") == 0) bit = 8U;
        if (bit) {
            if (modifiers & bit) return false;
            modifiers |= bit;
        } else {
            if (key[0] || strlen(part) > SHORTCUT_CHORD_MAX) return false;
            snprintf(key, sizeof(key), "%s", part);
        }
    }
    if (!key[0]) return false;
    output[0] = '\0';
    if ((modifiers & 1U) && !append_component(output, size, "SUPER")) return false;
    if ((modifiers & 2U) && !append_component(output, size, "CTRL")) return false;
    if ((modifiers & 4U) && !append_component(output, size, "SHIFT")) return false;
    if ((modifiers & 8U) && !append_component(output, size, "ALT")) return false;
    return append_component(output, size, key);
}

static bool copy_field(char *destination, size_t size, const char *source) {
    size_t length = strlen(source);
    if (length >= size) return false;
    memcpy(destination, source, length + 1U);
    return true;
}

static bool parse_record(char *line, shortcut_item *item) {
    char *fields[7] = {0};
    size_t count = 0U;
    fields[count++] = line;
    for (char *cursor = line; *cursor; cursor++) {
        if (*cursor != '\t') continue;
        *cursor = '\0';
        if (count >= sizeof(fields) / sizeof(fields[0])) return false;
        fields[count++] = cursor + 1;
    }
    if (count != sizeof(fields) / sizeof(fields[0])) return false;
    for (size_t index = 0U; index < count; index++) fields[index] = synapse_trim(fields[index]);
    if (!identifier(fields[0], SHORTCUT_ID_MAX)
        || !identifier(fields[1], SHORTCUT_CATEGORY_MAX) || !known_category(fields[1])
        || !bounded_plain_text(fields[2], SHORTCUT_CHORD_MAX, false)
        || !bounded_plain_text(fields[3], SHORTCUT_CHORD_MAX, false)
        || !bounded_plain_text(fields[4], SHORTCUT_LABEL_MAX, true)
        || !bounded_plain_text(fields[5], SHORTCUT_LABEL_MAX, true)
        || !identifier(fields[6], SHORTCUT_COMPAT_MAX) || !known_compatibility(fields[6]))
        return false;
    return copy_field(item->id, sizeof(item->id), fields[0])
        && copy_field(item->category, sizeof(item->category), fields[1])
        && copy_field(item->chord, sizeof(item->chord), fields[2])
        && copy_field(item->binding, sizeof(item->binding), fields[3])
        && normalize_chord(fields[3], item->normalized, sizeof(item->normalized))
        && copy_field(item->label_it, sizeof(item->label_it), fields[4])
        && copy_field(item->label_en, sizeof(item->label_en), fields[5])
        && copy_field(item->compatibility, sizeof(item->compatibility), fields[6]);
}

static const char *catalog_path(char *error, size_t error_size) {
    const char *override = getenv("SYNAPSE_SHORTCUTS_DATA");
    if (!override || !override[0]) return SYNAPSE_SHORTCUTS_DATA_DEFAULT;
    if (!string_equals(getenv("SYNAPSE_SHORTCUTS_ALLOW_TEST_DATA"), "1")) {
        snprintf(error, error_size, "SYNAPSE_SHORTCUTS_DATA requires test-data opt-in");
        return NULL;
    }
    if (override[0] != '/' || strlen(override) >= SYNAPSE_PATH_MAX) {
        snprintf(error, error_size, "test-data path must be bounded and absolute");
        return NULL;
    }
    return override;
}

static bool load_catalog(shortcut_catalog *catalog, char *error, size_t error_size) {
    const char *path = catalog_path(error, error_size);
    if (!path) return false;
    size_t size = 0U;
    errno = 0;
    char *content = synapse_read_file(path, SHORTCUT_MAX_DATA, &size);
    if (!content) {
        snprintf(error, error_size, "cannot read shortcut catalogue: %s",
                 errno ? strerror(errno) : "unavailable or oversized");
        return false;
    }
    if (strlen(content) != size) {
        snprintf(error, error_size, "shortcut catalogue contains an embedded NUL");
        free(content);
        return false;
    }
    catalog->count = 0U;
    size_t line_number = 0U;
    char *save = NULL;
    for (char *line = strtok_r(content, "\n", &save); line; line = strtok_r(NULL, "\n", &save)) {
        line_number++;
        size_t length = strlen(line);
        if (length && line[length - 1U] == '\r') line[--length] = '\0';
        char *trimmed = synapse_trim(line);
        if (!trimmed[0] || trimmed[0] == '#') continue;
        if (catalog->count >= SHORTCUT_MAX_ITEMS
            || !parse_record(trimmed, &catalog->items[catalog->count])) {
            snprintf(error, error_size, "invalid shortcut catalogue line %zu", line_number);
            free(content);
            return false;
        }
        for (size_t prior = 0U; prior < catalog->count; prior++) {
            if (strcmp(catalog->items[prior].id, catalog->items[catalog->count].id) == 0) {
                snprintf(error, error_size, "duplicate shortcut id at line %zu", line_number);
                free(content);
                return false;
            }
        }
        catalog->count++;
    }
    free(content);
    if (catalog->count == 0U) {
        snprintf(error, error_size, "shortcut catalogue is empty");
        return false;
    }
    return true;
}

static size_t find_conflicts(const shortcut_catalog *catalog,
                             shortcut_conflict conflicts[SHORTCUT_MAX_ITEMS]) {
    size_t count = 0U;
    for (size_t left = 0U; left < catalog->count; left++)
        for (size_t right = left + 1U; right < catalog->count; right++)
            if (strcmp(catalog->items[left].normalized,
                       catalog->items[right].normalized) == 0
                && count < SHORTCUT_MAX_ITEMS) {
                conflicts[count].first = left;
                conflicts[count].second = right;
                count++;
            }
    return count;
}

static const char *localized_label(const shortcut_item *item, presentation_locale locale) {
    return locale == LOCALE_IT ? item->label_it : item->label_en;
}

static const char *localized_category(const char *category, presentation_locale locale) {
    if (locale == LOCALE_EN) {
        if (strcmp(category, "navigation") == 0) return "Navigation";
        if (strcmp(category, "system") == 0) return "System";
        if (strcmp(category, "applications") == 0) return "Applications";
        if (strcmp(category, "window") == 0) return "Windows";
        if (strcmp(category, "workspace") == 0) return "Desktops";
        if (strcmp(category, "style") == 0) return "Style";
        return "Media";
    }
    if (strcmp(category, "navigation") == 0) return "Navigazione";
    if (strcmp(category, "system") == 0) return "Sistema";
    if (strcmp(category, "applications") == 0) return "Applicazioni";
    if (strcmp(category, "window") == 0) return "Finestre";
    if (strcmp(category, "workspace") == 0) return "Desktop";
    if (strcmp(category, "style") == 0) return "Stile";
    return "Multimedia";
}

static bool valid_query(const char *query) {
    if (!query) return true;
    if (strlen(query) > SHORTCUT_QUERY_MAX) return false;
    for (const unsigned char *cursor = (const unsigned char *)query; *cursor; cursor++)
        if (*cursor < 0x20U || *cursor == 0x7fU) return false;
    return true;
}

static size_t selected_indices(const shortcut_catalog *catalog, const cli_options *options,
                               size_t indices[SHORTCUT_MAX_ITEMS]) {
    int scores[SHORTCUT_MAX_ITEMS] = {0};
    size_t count = 0U;
    for (size_t index = 0U; index < catalog->count; index++) {
        int score = 1;
        if (options->query && options->query[0]) {
            char search[SHORTCUT_CHORD_MAX + SHORTCUT_LABEL_MAX + SHORTCUT_CATEGORY_MAX + 4U];
            snprintf(search, sizeof(search), "%s %s %s", catalog->items[index].chord,
                     localized_label(&catalog->items[index], options->locale),
                     localized_category(catalog->items[index].category, options->locale));
            score = synapse_fuzzy_score(options->query, search);
        }
        if (score <= 0) continue;
        size_t position = count;
        while (position > 0U && scores[position - 1U] < score) {
            scores[position] = scores[position - 1U];
            indices[position] = indices[position - 1U];
            position--;
        }
        scores[position] = score;
        indices[position] = index;
        count++;
    }
    return count;
}

static void render_list_text(const shortcut_catalog *catalog, const cli_options *options) {
    size_t indices[SHORTCUT_MAX_ITEMS];
    size_t count = selected_indices(catalog, options, indices);
    printf("%s\n\n", options->locale == LOCALE_IT ? "SCORCIATOIE SYNAPSE" : "SYNAPSE SHORTCUTS");
    printf("%-34s  %-42s  %s\n", options->locale == LOCALE_IT ? "TASTI" : "KEYS",
           options->locale == LOCALE_IT ? "AZIONE" : "ACTION",
           options->locale == LOCALE_IT ? "CATEGORIA" : "CATEGORY");
    for (size_t position = 0U; position < count; position++) {
        const shortcut_item *item = &catalog->items[indices[position]];
        printf("%-34s  %-42s  %s\n", item->chord,
               localized_label(item, options->locale),
               localized_category(item->category, options->locale));
    }
    if (count == 0U)
        printf("%s\n", options->locale == LOCALE_IT ? "Nessun risultato" : "No results");
    printf("\n%s\n", options->locale == LOCALE_IT
        ? "Guida di sola lettura: Invio non esegue comandi."
        : "Read-only guide: Enter does not execute commands.");
}

static void render_list_json(const shortcut_catalog *catalog, const cli_options *options) {
    size_t indices[SHORTCUT_MAX_ITEMS];
    size_t count = selected_indices(catalog, options, indices);
    fputs("{\"schema\":\"synapse.shortcuts/v1\",\"locale\":", stdout);
    synapse_json_string(stdout, options->locale == LOCALE_IT ? "it-IT" : "en-US");
    fputs(",\"source\":\"synapse-defaults/v1\",\"query\":", stdout);
    synapse_json_string(stdout, options->query ? options->query : "");
    printf(",\"count\":%zu,\"items\":[", count);
    for (size_t position = 0U; position < count; position++) {
        const shortcut_item *item = &catalog->items[indices[position]];
        if (position) fputc(',', stdout);
        fputs("{\"id\":", stdout); synapse_json_string(stdout, item->id);
        fputs(",\"category\":", stdout); synapse_json_string(stdout, item->category);
        fputs(",\"categoryLabel\":", stdout);
        synapse_json_string(stdout, localized_category(item->category, options->locale));
        fputs(",\"chord\":", stdout); synapse_json_string(stdout, item->chord);
        fputs(",\"label\":", stdout); synapse_json_string(stdout, localized_label(item, options->locale));
        fputs(",\"compatibility\":", stdout); synapse_json_string(stdout, item->compatibility);
        fputs(",\"available\":true}", stdout);
    }
    fputs("],\"semantics\":{\"viewOnly\":true,\"liveOverridesIncluded\":false,"
          "\"selectionExecutable\":false}}\n", stdout);
}

static void render_audit_text(const shortcut_catalog *catalog,
                              const shortcut_conflict *conflicts, size_t conflict_count,
                              presentation_locale locale) {
    size_t differences = 0U;
    for (size_t index = 0U; index < catalog->count; index++)
        if (strcmp(catalog->items[index].compatibility, "synapse-semantic") == 0
            || strcmp(catalog->items[index].compatibility, "synapse-extension") == 0)
            differences++;
    printf("%s: %zu\n", locale == LOCALE_IT ? "Scorciatoie" : "Shortcuts", catalog->count);
    printf("%s: %zu\n", locale == LOCALE_IT ? "Conflitti" : "Conflicts", conflict_count);
    printf("%s: %zu\n", locale == LOCALE_IT ? "Differenze Synapse dichiarate"
                                             : "Declared Synapse differences", differences);
    for (size_t index = 0U; index < conflict_count; index++) {
        const shortcut_item *left = &catalog->items[conflicts[index].first];
        const shortcut_item *right = &catalog->items[conflicts[index].second];
        printf("  %s: %s / %s\n", left->chord, left->id, right->id);
    }
    printf("%s\n", conflict_count == 0U
        ? (locale == LOCALE_IT ? "audit=PASS" : "audit=PASS")
        : (locale == LOCALE_IT ? "audit=CONFLITTO" : "audit=CONFLICT"));
}

static void render_audit_json(const shortcut_catalog *catalog,
                              const shortcut_conflict *conflicts, size_t conflict_count) {
    size_t differences = 0U;
    for (size_t index = 0U; index < catalog->count; index++)
        if (strcmp(catalog->items[index].compatibility, "synapse-semantic") == 0
            || strcmp(catalog->items[index].compatibility, "synapse-extension") == 0)
            differences++;
    printf("{\"schema\":\"synapse.shortcuts.audit/v1\",\"itemCount\":%zu,"
           "\"conflictCount\":%zu,\"declaredDifferenceCount\":%zu,\"conflicts\":[",
           catalog->count, conflict_count, differences);
    for (size_t index = 0U; index < conflict_count; index++) {
        const shortcut_item *left = &catalog->items[conflicts[index].first];
        const shortcut_item *right = &catalog->items[conflicts[index].second];
        if (index) fputc(',', stdout);
        fputs("{\"chord\":", stdout); synapse_json_string(stdout, left->chord);
        fputs(",\"firstId\":", stdout); synapse_json_string(stdout, left->id);
        fputs(",\"secondId\":", stdout); synapse_json_string(stdout, right->id);
        fputc('}', stdout);
    }
    printf("],\"approved\":%s}\n", conflict_count == 0U ? "true" : "false");
}

static bool parse_options(int argc, char **argv, int first, bool allow_query,
                          cli_options *options) {
    options->format = FORMAT_TEXT;
    options->locale = environment_locale();
    options->query = NULL;
    for (int index = first; index < argc; index++) {
        if (strcmp(argv[index], "--format") == 0 && index + 1 < argc) {
            if (!parse_format(argv[++index], &options->format)) return false;
        } else if (strcmp(argv[index], "--locale") == 0 && index + 1 < argc) {
            if (!parse_locale(argv[++index], &options->locale)) return false;
        } else if (allow_query && strcmp(argv[index], "--query") == 0 && index + 1 < argc) {
            options->query = argv[++index];
            if (!valid_query(options->query)) return false;
        } else return false;
    }
    return true;
}

int main(int argc, char **argv) {
    setlocale(LC_ALL, "");
    if (argc == 2 && (strcmp(argv[1], "--version") == 0 || strcmp(argv[1], "-V") == 0)) {
        printf("synapse-shortcuts %s\n", SYNAPSE_SHORTCUTS_VERSION);
        return 0;
    }
    if (argc == 2 && (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0)) {
        usage(stdout);
        return 0;
    }
    if (argc < 2 || (strcmp(argv[1], "list") != 0 && strcmp(argv[1], "audit") != 0)) {
        usage(stderr);
        return 2;
    }
    bool listing = strcmp(argv[1], "list") == 0;
    cli_options options;
    if (!parse_options(argc, argv, 2, listing, &options)) {
        fputs("synapse-shortcuts: invalid option or value\n", stderr);
        return 2;
    }
    shortcut_catalog catalog;
    char error[SHORTCUT_ERROR_MAX] = "";
    if (!load_catalog(&catalog, error, sizeof(error))) {
        fprintf(stderr, "synapse-shortcuts: %s\n", error[0] ? error : "invalid catalogue");
        return 1;
    }
    shortcut_conflict conflicts[SHORTCUT_MAX_ITEMS];
    size_t conflict_count = find_conflicts(&catalog, conflicts);
    if (listing && conflict_count) {
        fputs("synapse-shortcuts: catalogue contains conflicting chords\n", stderr);
        return 1;
    }
    if (listing) {
        if (options.format == FORMAT_JSON) render_list_json(&catalog, &options);
        else render_list_text(&catalog, &options);
        return 0;
    }
    if (options.format == FORMAT_JSON) render_audit_json(&catalog, conflicts, conflict_count);
    else render_audit_text(&catalog, conflicts, conflict_count, options.locale);
    return conflict_count == 0U ? 0 : 4;
}
