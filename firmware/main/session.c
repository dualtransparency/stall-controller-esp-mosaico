#include "session.h"
#include "esp_iris.h"
#include "esp_random.h"
#include "mosaico_nand_storage.h"
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <stdatomic.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

#ifndef LOG_DIR
#define LOG_DIR "/nand/stall"
#endif
static atomic_int mount_result = ATOMIC_VAR_INIT(ESP_ERR_INVALID_STATE);
static char name[64];
static uint32_t session_id;
static unsigned segment, lines;
static bool active;
static const char *state = "starting";

static esp_err_t volume_state(void *unused)
{
    (void)unused;
    return atomic_load(&mount_result);
}

void session_register(void)
{
    const esp_iris_file_volume_config_t volume = {
        .id = "stall", .base_path = LOG_DIR,
        .capabilities = ESP_IRIS_FILE_VOLUME_READ | ESP_IRIS_FILE_VOLUME_LIST,
    };
    ESP_ERROR_CHECK_WITHOUT_ABORT(esp_iris_file_volume_register_deferred(&volume, volume_state, NULL));
}

void session_mount(void)
{
    esp_err_t err = mosaico_nand_storage_mount(NULL);
    if (err == ESP_OK && mkdir(LOG_DIR, 0755) != 0) {
        /* Publish the Iris volume only if its root is a directory. */
        struct stat info;
        if (errno != EEXIST || stat(LOG_DIR, &info) != 0 || !S_ISDIR(info.st_mode)) {
            err = ESP_FAIL;
        }
    }
    atomic_store(&mount_result, err == ESP_ERR_INVALID_STATE ? ESP_FAIL : err);
    active = err == ESP_OK;
    state = active ? "ready" : "mount_error";
    session_id = esp_random();
}

const char *session_status(void) { return state; }
const char *session_file(void) { return name[0] ? name + sizeof(LOG_DIR) : "--"; }

void session_stop(void)
{
    if (active) state = "stopped";
    active = false;
}

bool session_write(const char *json)
{
    if (!active) return false;
    /* Each segment is immutable after 300 rows. O_EXCL protects previous boots. */
    int fd = -1;
    if (!lines) {
        for (unsigned attempt = 0; attempt < 8; ++attempt) {
            snprintf(name, sizeof(name), LOG_DIR "/%08" PRIx32 "-%04u.jsonl", session_id, segment);
            fd = open(name, O_CREAT | O_EXCL | O_WRONLY, 0644);
            if (fd >= 0 || errno != EEXIST) break;
            session_id = esp_random();
        }
    } else {
        fd = open(name, O_APPEND | O_WRONLY);
    }
    FILE *fp = fd >= 0 ? fdopen(fd, "a") : NULL;
    bool ok = false;
    if (fp) {
        ok = fprintf(fp, "%s\n", json) > 0 && fflush(fp) == 0 && fsync(fd) == 0;
        if (fclose(fp) != 0) ok = false;
    } else if (fd >= 0) {
        close(fd);
    }
    if (!ok) {
        active = false;
        state = "write_error";
        return false;
    }
    if (++lines == 300) { ++segment; lines = 0; }
    state = "recording";
    return true;
}
