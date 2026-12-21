#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static void trim_inplace(char *s) {
    char *p = s;
    while (*p && isspace((unsigned char)*p)) p++;
    if (p != s) memmove(s, p, strlen(p) + 1);
    size_t len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) {
        s[--len] = '\0';
    }
}

static void apply_kv(const char *key, const char *val, FILE *logf, const char *src) {
    if (!key || !val || key[0] == '\0') return;
    /* Only allow PG_* keys to prevent accidental system env corruption */
    if (strncmp(key, "PG_", 3) != 0) {
        if (logf) fprintf(logf, "[SKIP] %s (%s): must start with PG_\n", key, src);
        return;
    }
    setenv(key, val, 1);
    if (logf) fprintf(logf, "[SET]  %s=%s (%s)\n", key, val, src);
}

static void load_ini_overrides(const char *ini_path, FILE *logf) {
    FILE *f = fopen(ini_path, "r");
    if (!f) {
        if (logf) fprintf(logf, "[INFO] no override file at %s (using built-in 15PM defaults)\n", ini_path);
        return;
    }
    char line[512];
    while (fgets(line, sizeof(line), f)) {
        trim_inplace(line);
        if (line[0] == '\0' || line[0] == '#' || line[0] == ';') continue;
        char *eq = strchr(line, '=');
        if (!eq) continue;
        *eq = '\0';
        char *key = line;
        char *val = eq + 1;
        trim_inplace(key);
        trim_inplace(val);
        apply_kv(key, val, logf, "pg_tune.ini");
    }
    fclose(f);
}

__attribute__((constructor))
static void pg_tune_init(void) {
    const char *home = getenv("HOME");
    char ini_path[1024];
    char log_path[1024];
    FILE *logf = NULL;

    if (home && home[0] != '\0') {
        snprintf(ini_path, sizeof(ini_path), "%s/Documents/pg_tune.ini", home);
        snprintf(log_path, sizeof(log_path), "%s/Documents/pg_tune_applied.log", home);
        logf = fopen(log_path, "w");
    } else {
        ini_path[0] = '\0';
    }

    if (logf) {
        time_t now = time(NULL);
        fprintf(logf, "pg_tune v1.0 loaded at %ld\n", (long)now);
        fprintf(logf, "target: iPhone 15 Pro Max (A17 Pro 2P+4E) 60fps high-quality tune\n");
    }

    /* Built-in 15 Pro Max defaults: zero graphics downgrade, unlock CPU headroom */
    apply_kv("PG_QOS_MAP", "1", logf, "default-15pm");
    apply_kv("PG_ENGINE_CORES", "4", logf, "default-15pm");
    apply_kv("PG_SHARED_TABLES", "1", logf, "default-15pm");

    /* Optional hot overrides from Files -> On My iPhone -> GTA V Port -> pg_tune.ini */
    if (ini_path[0] != '\0') {
        load_ini_overrides(ini_path, logf);
    }

    if (logf) {
        fflush(logf);
        fclose(logf);
    }
}
