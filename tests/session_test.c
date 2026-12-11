/* run.sh launches each scenario in a fresh process, matching MCU reboots. */
#include "session.h"
#include "esp_iris.h"
#include "esp_random.h"
#include "mosaico_nand_storage.h"
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
/* session.c compiles with fsync redirected to the wrapper below. */
#undef fsync
#include <unistd.h>

static esp_err_t mount_error;
static esp_err_t (*volume_status)(void *);
static unsigned random_calls, sync_calls;
static bool fail_sync;

uint32_t esp_random(void)
{
    return 0x1234abcd + random_calls++;
}

int test_fsync(int fd)
{
    ++sync_calls;
    if (fail_sync) {
        errno = EIO;
        return -1;
    }
    return fsync(fd);
}

esp_err_t esp_iris_file_volume_register_deferred(
    const esp_iris_file_volume_config_t *config, esp_err_t (*status)(void *), void *ctx)
{
    assert(strcmp(config->id, "stall") == 0 && strcmp(config->base_path, LOG_DIR) == 0);
    assert(config->capabilities == (ESP_IRIS_FILE_VOLUME_READ | ESP_IRIS_FILE_VOLUME_LIST));
    assert(ctx == NULL);
    volume_status = status;
    return ESP_OK;
}

esp_err_t mosaico_nand_storage_mount(const mosaico_nand_storage_config_t *config)
{
    assert(config == NULL);
    return mount_error;
}

static void check_file(const char *path, unsigned start, unsigned count)
{
    FILE *fp = fopen(path, "r");
    assert(fp);
    char row[80], expected[80];
    for (unsigned i = start; i < start + count; ++i) {
        snprintf(expected, sizeof(expected), "{\"seq\":%u}\n", i);
        assert(fgets(row, sizeof(row), fp) && strcmp(expected, row) == 0);
    }
    assert(fgetc(fp) == EOF && !ferror(fp));
    assert(fclose(fp) == 0);
}

static void rollover(void)
{
    const char *first = LOG_DIR "/1234abcd-0000.jsonl";
    const char *second = LOG_DIR "/1234abcd-0001.jsonl";
    for (unsigned i = 0; i < 302; ++i) {
        char row[64];
        snprintf(row, sizeof(row), "{\"seq\":%u}", i);
        assert(session_write(row));
        assert(sync_calls == i + 1);
        if (i == 0) check_file(first, 0, 1);
        if (i == 299) {
            check_file(first, 0, 300);
            assert(access(second, F_OK) == -1 && errno == ENOENT);
        }
    }
    assert(strcmp(session_status(), "recording") == 0);
    assert(strcmp(session_file(), "1234abcd-0001.jsonl") == 0);
    session_stop();
    assert(strcmp(session_status(), "stopped") == 0);
    assert(!session_write("unexpected") && sync_calls == 302);
    assert(volume_status(NULL) == ESP_OK); /* File downloads remain available. */
    check_file(first, 0, 300);
    check_file(second, 300, 2);
}

int main(int argc, char **argv)
{
    assert(argc == 2 && strcmp(session_status(), "starting") == 0);
    session_register();
    assert(volume_status && volume_status(NULL) == ESP_ERR_INVALID_STATE);
    assert(strcmp(session_file(), "--") == 0);
    if (strcmp(argv[1], "mount-error") == 0) mount_error = ESP_ERR_INVALID_STATE;
    if (strcmp(argv[1], "not-directory") == 0) {
        FILE *fp = fopen(LOG_DIR, "wx");
        assert(fp && fclose(fp) == 0);
    }
    session_mount();
    if (strcmp(argv[1], "mount-error") == 0 || strcmp(argv[1], "not-directory") == 0) {
        assert(strcmp(session_status(), "mount_error") == 0);
        assert(volume_status(NULL) == ESP_FAIL && !session_write("{}") && !sync_calls);
        return 0;
    }
    assert(volume_status(NULL) == ESP_OK && strcmp(session_status(), "ready") == 0);
    if (strcmp(argv[1], "rollover") == 0) {
        rollover();
    } else if (strcmp(argv[1], "restart") == 0) {
        /* run.sh reuses rollover's directory and intentionally repeats the RNG. */
        assert(session_write("{\"seq\":0}"));
        assert(random_calls == 2 && strcmp(session_file(), "1234abce-0000.jsonl") == 0);
        check_file(LOG_DIR "/1234abcd-0000.jsonl", 0, 300);
        check_file(LOG_DIR "/1234abcd-0001.jsonl", 300, 2);
        check_file(LOG_DIR "/1234abce-0000.jsonl", 0, 1);
    } else if (strcmp(argv[1], "removed") == 0) {
        assert(session_write("{}") && unlink(LOG_DIR "/1234abcd-0000.jsonl") == 0);
        assert(!session_write("{}") && strcmp(session_status(), "write_error") == 0);
        assert(access(LOG_DIR "/1234abcd-0000.jsonl", F_OK) == -1 && errno == ENOENT);
        assert(!session_write("{}") && sync_calls == 1);
    } else {
        assert(strcmp(argv[1], "sync-failed") == 0);
        fail_sync = true;
        assert(!session_write("{}") && strcmp(session_status(), "write_error") == 0);
        fail_sync = false;
        assert(!session_write("{}") && sync_calls == 1);
    }
    return 0;
}
