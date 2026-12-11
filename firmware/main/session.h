#pragma once
#include <stdbool.h>
void session_register(void);
void session_mount(void);
bool session_write(const char *json);
const char *session_status(void);
const char *session_file(void);
void session_stop(void);
