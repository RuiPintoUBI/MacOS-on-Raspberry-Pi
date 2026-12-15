#pragma once
#include <fcntl.h>
#include <unistd.h>
static inline int dtvdrm_open(void) {
    return open("/dev/dri/renderD128", O_RDWR | O_CLOEXEC);
}
static inline int dtvdrm_close(int fd) {
    return close(fd);
}
