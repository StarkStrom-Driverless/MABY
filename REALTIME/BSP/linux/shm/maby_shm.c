#include "maby_shm.h"
#include "maby_mem.h"
#include "maby_print.h"

#include <stdio.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

struct MABY_SHM_HDL {
    size_t len;
    uint32_t address;
    char* name;
    void* data;
    bool owner;
};

static MABY_SHM_HDL* maby_shm_map(uint32_t address, size_t len, bool owner) {
    if (len == 0) {
        return NULL;
    }

    MABY_SHM_HDL* hdl = (MABY_SHM_HDL*) maby_mem_calloc(sizeof(MABY_SHM_HDL));
    if (hdl == NULL) {
        return NULL;
    }

    hdl->len     = len;
    hdl->address = address;
    hdl->owner   = owner;

    hdl->name = maby_mem_calloc(sizeof(char) * MABY_SHM_MAX_NAME_LEN);
    if (hdl->name == NULL) {
        maby_mem_free(hdl);
        return NULL;
    }

    snprintf(hdl->name, MABY_SHM_MAX_NAME_LEN, "/maby_shm_%x", address);

    int fd;
    if (owner) {
        shm_unlink(hdl->name);
        fd = shm_open(hdl->name, O_CREAT | O_EXCL | O_RDWR, 0644);
    } else {
        fd = shm_open(hdl->name, O_RDWR, 0644);
    }
    if (fd == -1) {
        goto err;
    }

    if (owner) {
        if (ftruncate(fd, (off_t) len) == -1) {
            goto err_unlink;
        }
    } else {
        struct stat st;
        if (fstat(fd, &st) == -1 || (size_t) st.st_size != len) {
            goto err_fd;
        }
    }

    hdl->data = mmap(NULL, len, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (hdl->data == MAP_FAILED) {
        goto err_unlink;
    }

    close(fd);

    return hdl;

err_unlink:
    if (owner) {
        shm_unlink(hdl->name);
    }
err_fd:
    close(fd);
err:
    maby_mem_free(hdl->name);
    maby_mem_free(hdl);
    return NULL;
}

MABY_SHM_HDL* maby_shm_create(uint32_t address, size_t len) {
    return maby_shm_map(address, len, true);
}

MABY_SHM_HDL* maby_shm_open(uint32_t address, size_t len) {
    MABY_SHM_HDL* hdl = maby_shm_map(address, len, false);
    if (hdl == NULL) return hdl;
    MABY_PRINT(MABY_LOG_DEBUG, "Shared Memory size: %zu", len);
    return hdl;
}

void* maby_shm_get(MABY_SHM_HDL* hdl) {
    if (hdl == NULL) {
        return NULL;
    }

    return hdl->data;
}

MABY_RET maby_shm_destroy(MABY_SHM_HDL* hdl) {
    if (hdl == NULL) {
        return MABY_ERR;
    }

    MABY_RET ret = MABY_OK;

    if (munmap(hdl->data, hdl->len) != 0) {
        ret = MABY_ERR;
    }

    if (hdl->owner && shm_unlink(hdl->name) != 0) {
        ret = MABY_ERR;
    }

    maby_mem_free(hdl->name);
    maby_mem_free(hdl);

    return ret;
}

