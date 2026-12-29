// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT

#include "dk_files.h"
#include <ctype.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "dk_platform.h"

#define ARCHIVE       "NUKEM2.CMP"
#define DIRECTORY     4000  // bytes: 200 entries of 20
#define LARGEST       (32u * 1024 * 1024)
#define LARGEST_SAVE  (64 * 1024)
#define SAVE_NAME_LEN 10  // "NUKEM2.-xx"

static uint8_t* archive;
static uint32_t archive_size;

// The files that the game writes, whole in memory while they are open. Those
// of the running game (checkpoint, start of the level) are never written: the
// original removes them at its end.
typedef struct {
    char     id[3];
    uint8_t* data;
    uint32_t size;
} memory_file_t;
static memory_file_t in_memory[] = {{.id = "SB"}, {.id = "ST"}, {.id = "SZ"}};
#define MEMORY_FILES ((int)(sizeof(in_memory) / sizeof(in_memory[0])))

static const char KEPT[][3] = {"GT", "NM", "S1", "S2", "S3", "S4", "S5", "S6", "S7", "S8", "V1", "V2", "V3", "V4"};
#define KEPT_FILES ((int)(sizeof(KEPT) / sizeof(KEPT[0])))

typedef struct {
    bool     used, writing, whole;
    char     id[3];  // empty: the archive
    uint8_t* data;
    uint32_t size, room, at;
} open_file_t;
static open_file_t open_files[8];
static bool        failed;

static uint32_t word32(const uint8_t* p) {
    return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

static uint32_t sum_of(const uint8_t* data, uint32_t size) {
    uint32_t sum = 2166136261u;
    for (uint32_t i = 0; i < size; i++) {
        sum = (sum ^ data[i]) * 16777619u;
    }
    return sum;
}

// Straight into an aligned buffer: the badge's card is slow in small pieces.
static uint8_t* load(const char* path, uint32_t largest, uint32_t* size) {
    const int fd = open(path, O_RDONLY);
    if (fd < 0) {
        return NULL;
    }
    uint8_t*   data   = NULL;
    const long length = lseek(fd, 0, SEEK_END);
    if (length >= 0 && (unsigned long)length <= largest && lseek(fd, 0, SEEK_SET) == 0) {
        data      = dkp_alloc((size_t)length + 1);
        long done = 0;
        while (data != NULL && done < length) {
            const long    left = length - done;
            const ssize_t got  = read(fd, data + done, (size_t)(left < 256 * 1024 ? left : 256 * 1024));
            if (got <= 0) {
                free(data);
                data = NULL;
            } else {
                done += got;
            }
        }
        *size = (uint32_t)length;
    }
    close(fd);
    return data;
}

uint8_t* dk_whole_file(const char* name, uint32_t* size) {
    char path[200], upper[16];
    int  i = 0;
    for (; name[i] != '\0' && i < (int)sizeof(upper) - 1; i++) {
        upper[i] = (char)toupper((unsigned char)name[i]);
    }
    upper[i] = '\0';
    snprintf(path, sizeof(path), "%s/%s", dkp_data_dir(), upper);
    return load(path, LARGEST, size);
}

// Saved files

static void path_of(char* path, size_t size, const char* id) {
    snprintf(path, size, "%s/NUKEM2.-%s", dkp_save_dir(), id);
}

// The new content on its way to the file: with a mark, its size and a sum at
// the end, so that one that was cut off is known.
static void new_path_of(char* path, size_t size, const char* id) {
    snprintf(path, size, "%s/DUKE2-%s.NEW", dkp_save_dir(), id);
}

static const uint8_t MARK[4] = {'D', 'K', '2', 'N'};
#define TAIL 12

static bool write_file(const char* path, const uint8_t* data, uint32_t size, bool tail) {
    FILE* f = fopen(path, "wb");
    if (f == NULL) {
        return false;
    }
    bool ok = fwrite(data, 1, size, f) == size;
    if (tail) {
        const uint32_t sum = sum_of(data, size);
        uint8_t        end[TAIL];
        memcpy(end, MARK, 4);
        for (int i = 0; i < 4; i++) {
            end[4 + i] = (uint8_t)(size >> (8 * i));
            end[8 + i] = (uint8_t)(sum >> (8 * i));
        }
        ok = ok && fwrite(end, 1, TAIL, f) == TAIL;
    }
    ok = ok && fflush(f) == 0 && fsync(fileno(f)) == 0;
    return fclose(f) == 0 && ok;
}

// A whole .NEW file, without its tail.
static uint8_t* load_new(const char* id, uint32_t* size) {
    char path[200];
    new_path_of(path, sizeof(path), id);
    uint8_t* data = load(path, LARGEST_SAVE + TAIL, size);
    if (data == NULL) {
        return NULL;
    }
    if (*size >= TAIL) {
        const uint8_t* end = data + *size - TAIL;
        *size -= TAIL;
        if (memcmp(end, MARK, 4) == 0 && word32(end + 4) == *size && word32(end + 8) == sum_of(data, *size)) {
            return data;
        }
    }
    free(data);
    return NULL;
}

static uint8_t* load_saved(const char* id, uint32_t* size) {
    uint8_t* data = load_new(id, size);
    if (data != NULL) {
        return data;
    }
    char path[200];
    path_of(path, sizeof(path), id);
    return load(path, LARGEST_SAVE, size);
}

// First the .NEW file, then the file itself. At every moment one of the two
// is whole. A .NEW file that stays goes before the file.
static bool save(const char* id, const uint8_t* data, uint32_t size) {
    uint32_t old_size;
    uint8_t* old  = load_saved(id, &old_size);
    const bool same = old != NULL && old_size == size && memcmp(old, data, size) == 0;
    free(old);
    if (same) {
        return true;
    }
    char path[200], new_path[200];
    path_of(path, sizeof(path), id);
    new_path_of(new_path, sizeof(new_path), id);
    if (!write_file(new_path, data, size, true)) {
        remove(new_path);
        return false;
    }
    if (write_file(path, data, size, false)) {
        remove(new_path);
    }
    return true;
}

static void finish_cut_off(void) {
    for (int i = 0; i < KEPT_FILES; i++) {
        char path[200], new_path[200];
        new_path_of(new_path, sizeof(new_path), KEPT[i]);
        if (access(new_path, F_OK) != 0) {
            continue;
        }
        uint32_t size;
        uint8_t* data = load_new(KEPT[i], &size);
        path_of(path, sizeof(path), KEPT[i]);
        const bool done = data == NULL || write_file(path, data, size, false);
        char       line[100];
        snprintf(line, sizeof(line), "A cut-off save of NUKEM2.-%s: %s", KEPT[i],
                 data == NULL ? "the old file stays" : (done ? "finished" : "NOT finished"));
        dkp_log(!done, line);
        if (done) {
            remove(new_path);
        }
        free(data);
    }
}

const char* dk_files_init(void) {
    static char text[200];
    archive = dk_whole_file(ARCHIVE, &archive_size);
    if (archive == NULL) {
        snprintf(text, sizeof(text), "%s is not there, or could not be read.", ARCHIVE);
        return text;
    }
    int files = 0;
    if (archive_size > DIRECTORY) {
        for (; files * 20 < DIRECTORY && archive[files * 20] != 0; files++) {
            const uint32_t offset = word32(archive + files * 20 + 12), size = word32(archive + files * 20 + 16);
            if (offset > archive_size || size > archive_size - offset) {
                snprintf(text, sizeof(text), "%s is not whole: %.12s is missing.", ARCHIVE,
                         (const char*)archive + files * 20);
                return text;
            }
        }
    }
    // The shareware version has 3 episodes less, and other names in it.
    if (files < 100) {
        snprintf(text, sizeof(text), "%s is not that of the full version.", ARCHIVE);
        return text;
    }
    snprintf(text, sizeof(text), "%s: %u bytes, %d files", ARCHIVE, (unsigned)archive_size, files);
    dkp_log(false, text);
    finish_cut_off();
    return NULL;
}

// "NUKEM2.-XY" to "XY".
static bool save_id(const char* name, char* id) {
    if (strlen(name) != SAVE_NAME_LEN || strncasecmp(name, "NUKEM2.-", 8) != 0) {
        return false;
    }
    id[0] = (char)toupper((unsigned char)name[8]);
    id[1] = (char)toupper((unsigned char)name[9]);
    id[2] = '\0';
    return true;
}

static memory_file_t* memory_file(const char* id) {
    for (int i = 0; i < MEMORY_FILES; i++) {
        if (strcmp(in_memory[i].id, id) == 0) {
            return &in_memory[i];
        }
    }
    return NULL;
}

int dk_open(const char* name, int flags, ...) {
    int fd = 0;
    while (fd < (int)(sizeof(open_files) / sizeof(open_files[0])) && open_files[fd].used) {
        fd++;
    }
    if (fd == (int)(sizeof(open_files) / sizeof(open_files[0]))) {
        return -1;
    }
    open_file_t f = {.used = true, .writing = (flags & O_CREAT) != 0, .whole = true};
    if (strcasecmp(name, ARCHIVE) == 0 && !f.writing) {
        f.data = archive;
        f.size = archive_size;
    } else if (save_id(name, f.id)) {
        if (!f.writing) {
            const memory_file_t* m = memory_file(f.id);
            if (m != NULL) {
                f.data = m->data != NULL ? dkp_alloc(m->size + 1) : NULL;
                f.size = m->size;
                if (f.data != NULL) {
                    memcpy(f.data, m->data, m->size);
                }
            } else {
                f.data = load_saved(f.id, &f.size);
            }
            if (f.data == NULL) {
                return -1;
            }
        }
    } else {
        return -1;  // the names of the archive come from its directory
    }
    open_files[fd] = f;
    return fd;
}

static open_file_t* file_of(int fd) {
    return fd >= 0 && fd < (int)(sizeof(open_files) / sizeof(open_files[0])) && open_files[fd].used ? &open_files[fd]
                                                                                                    : NULL;
}

void dk_close(int fd) {
    open_file_t* f = file_of(fd);
    if (f == NULL) {
        return;
    }
    if (f->id[0] != '\0') {
        memory_file_t* m = memory_file(f->id);
        if (f->writing && m != NULL && f->whole) {
            free(m->data);
            m->data = f->data;
            m->size = f->size;
            f->data = NULL;
        } else if (f->writing && m == NULL && (!f->whole || !save(f->id, f->data, f->size))) {
            char line[60];
            snprintf(line, sizeof(line), "NUKEM2.-%s could not be written", f->id);
            dkp_log(true, line);
            failed = true;
        }
        free(f->data);
    }
    f->used = false;
}

bool dk_write_failed(void) {
    const bool was = failed;
    failed         = false;
    return was;
}

uint32_t dk_length(int fd) {
    const open_file_t* f = file_of(fd);
    return f != NULL ? f->size : 0;
}

int32_t dk_seek(int fd, int32_t offset, int whence) {
    open_file_t* f = file_of(fd);
    if (f == NULL) {
        return -1;
    }
    const int64_t at = (whence == SEEK_SET ? 0 : whence == SEEK_CUR ? (int64_t)f->at : (int64_t)f->size) + offset;
    f->at            = at < 0 ? 0 : (at > (int64_t)f->size ? f->size : (uint32_t)at);
    return (int32_t)f->at;
}

uint16_t dk_read(int fd, void* buffer, uint16_t size) {
    open_file_t*   f    = file_of(fd);
    const uint32_t left = f != NULL && !f->writing ? f->size - f->at : 0;
    const uint32_t n    = size < left ? size : left;
    if (n > 0) {
        memcpy(buffer, f->data + f->at, n);
        f->at += n;
    }
    memset((uint8_t*)buffer + n, 0, size - n);
    return (uint16_t)n;
}

void dk_write(int fd, const void* data, uint16_t size) {
    open_file_t* f = file_of(fd);
    if (f == NULL || !f->writing) {
        return;
    }
    if (f->size + size > f->room) {
        const uint32_t room = f->size + size + 256;
        uint8_t*       more = room <= LARGEST_SAVE ? dkp_alloc(room) : NULL;
        if (more == NULL) {
            f->whole = false;
            return;
        }
        if (f->size > 0) {
            memcpy(more, f->data, f->size);
        }
        free(f->data);
        f->data = more;
        f->room = room;
    }
    memcpy(f->data + f->size, data, size);
    f->size += size;
}
