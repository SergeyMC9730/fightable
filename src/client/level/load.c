
//          Sergei Baigerov 2024 - 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <fightable/level.h>
#include <fightable/block.h>
#include <fightable/block_library.h>
#include <fightable/state.h>
#include <fightable/notif_mgr.h>
#include <fightable/nbt_tools.h>
#include <fightable/translation.h>
#include <limits.h>
#include <stdio.h>

enum {
    LEVEL_MAX_FILE_BYTES = 64 * 1024 * 1024,
    LEVEL_MAX_BLOCKS = 3000000,
    LEVEL_MAX_NBT_BYTES = 1024 * 1024,
    LEVEL_MAX_NBT_DEPTH = 64,
    LEVEL_MAX_NBT_TAGS = 1000000
};

struct level_nbt_cursor {
    const uint8_t *data;
    size_t remaining;
    unsigned int tags_left;
};

static bool _fLevelNbtRead(struct level_nbt_cursor *cursor, size_t bytes, uint32_t *value) {
    if (bytes > cursor->remaining) return false;
    if (value) {
        *value = 0;
        for (size_t i = 0; i < bytes; i++) {
            *value = (*value << 8) | cursor->data[i];
        }
    }
    cursor->data += bytes;
    cursor->remaining -= bytes;
    return true;
}

static bool _fLevelNbtSkipString(struct level_nbt_cursor *cursor) {
    uint32_t length;
    // libnbt reads both name and string lengths as signed 16-bit values.
    return _fLevelNbtRead(cursor, 2, &length) && length <= INT16_MAX &&
           _fLevelNbtRead(cursor, length, NULL);
}

static bool _fLevelNbtCheckTag(struct level_nbt_cursor *cursor, uint32_t type, bool named,
                              unsigned int depth) {
    if (depth == LEVEL_MAX_NBT_DEPTH || cursor->tags_left == 0) return false;
    cursor->tags_left--;
    if (named && !_fLevelNbtSkipString(cursor)) return false;

    uint32_t count, child;
    size_t width;
    switch (type) {
        case NBT_TYPE_BYTE: return _fLevelNbtRead(cursor, 1, NULL);
        case NBT_TYPE_SHORT: return _fLevelNbtRead(cursor, 2, NULL);
        case NBT_TYPE_INT:
        case NBT_TYPE_FLOAT: return _fLevelNbtRead(cursor, 4, NULL);
        case NBT_TYPE_LONG:
        case NBT_TYPE_DOUBLE: return _fLevelNbtRead(cursor, 8, NULL);
        case NBT_TYPE_STRING: return _fLevelNbtSkipString(cursor);
        case NBT_TYPE_BYTE_ARRAY:
        case NBT_TYPE_INT_ARRAY:
        case NBT_TYPE_LONG_ARRAY:
            width = type == NBT_TYPE_BYTE_ARRAY ? 1 : (type == NBT_TYPE_INT_ARRAY ? 4 : 8);
            return _fLevelNbtRead(cursor, 4, &count) && count <= INT32_MAX &&
                   count <= cursor->remaining / width &&
                   _fLevelNbtRead(cursor, count * width, NULL);
        case NBT_TYPE_LIST:
            if (!_fLevelNbtRead(cursor, 1, &child) || child > NBT_TYPE_LONG_ARRAY ||
                !_fLevelNbtRead(cursor, 4, &count) || count > cursor->tags_left ||
                (child == NBT_TYPE_END && count != 0)) return false;
            for (uint32_t i = 0; i < count; i++) {
                if (!_fLevelNbtCheckTag(cursor, child, false, depth + 1)) return false;
            }
            return true;
        case NBT_TYPE_COMPOUND:
            while (_fLevelNbtRead(cursor, 1, &child)) {
                if (child == NBT_TYPE_END) return true;
                if (!_fLevelNbtCheckTag(cursor, child, true, depth + 1)) return false;
            }
            return false;
        default:
            return false;
    }
}

static bool _fLevelRead(FILE *file, long *remaining, void *value, size_t size) {
    if (size > (unsigned long)*remaining || fread(value, 1, size, file) != size) return false;
    *remaining -= (long)size;
    return true;
}

static int _fLevelCompareEntries(const void *left, const void *right) {
    unsigned int a = (*(const struct flevel_registry_entry *const *)left)->id;
    unsigned int b = (*(const struct flevel_registry_entry *const *)right)->id;
    return (a > b) - (a < b);
}

struct flevel* _fLevelLoadFromFile(const char* filename) {
    if (!filename) return NULL;

    TraceLog(LOG_ERROR, "Opening level %s", filename);

    FILE *file = fopen(filename, "rb");
    if (!file) {
        TraceLog(LOG_ERROR, "Could not open level %s", filename);
        return NULL;
    }

    struct flevel *level = NULL;
    struct fblock *blocks = NULL;
    struct flevel_registry_entry **entries = NULL;
    unsigned int entry_count = 0, entries_loaded = 0, last_entry_id = 0;

    if (fseek(file, 0, SEEK_END) != 0) {
        TraceLog(LOG_ERROR, "Unexpected end of file");
        goto done;
    }
    long remaining = ftell(file);
    if (remaining < 0 || remaining > LEVEL_MAX_FILE_BYTES || fseek(file, 0, SEEK_SET) != 0) {
        TraceLog(LOG_ERROR, "File size is outside the size boundaries (max=64MB)");
        goto done;
    }

    uint16_t version, width, height;
    uint32_t objects;
#define READ(value) _fLevelRead(file, &remaining, &(value), sizeof(value))
    if (!READ(version) || !READ(width) || !READ(height) || !READ(objects)) {
        TraceLog(LOG_ERROR, "Failed to read level metadata");
        goto done;
    }

    TraceLog(LOG_INFO, "Level format version: %d (current: %d)", version, LEVEL_FORMAT_VERSION);

    if (version < 2 || version > LEVEL_FORMAT_VERSION) {
        TraceLog(LOG_ERROR, "Level parser cannot process levels outside [v2; v%d] level format revisions", LEVEL_FORMAT_VERSION);
        goto done;
    }

    if (version >= 4) {
        uint8_t endianness;
#ifdef TARGET_BIG_ENDIAN
        const uint8_t native_endianness = 1;
#else
        const uint8_t native_endianness = 0;
#endif
        if (!READ(endianness) || endianness != native_endianness) {
            TraceLog(LOG_ERROR, "Level was saved on a processor with different endianess");
            goto done;
        }
    }

    unsigned int record_size = version == 2 ? 9 : (version == 3 ? 11 : 13);
    if (objects > LEVEL_MAX_BLOCKS || objects > (unsigned long)remaining / record_size) goto done;
    if (objects) {
        blocks = calloc(objects, sizeof(*blocks));
        if (!blocks) {
            TraceLog(LOG_ERROR, "Failed to allocate memory for block data");
            goto done;
        }
    }

    if (version < 4 && objects) {
        entries = calloc(objects, sizeof(*entries));
        if (!entries) {
            TraceLog(LOG_ERROR, "Failed to allocate memory for block entries");
            goto done;
        }
    }

    const unsigned int available_blocks = _fBlockGetAvailable()->total;
    for (uint32_t i = 0; i < objects; i++) {
        uint16_t id, layer_id = 0, group_id = 0;
        int16_t x, y;
        uint32_t registry_id = 0;
        uint8_t bitdata;
        if (!READ(id) || !READ(x) || !READ(y)) goto done;
        if (version < 4 && !READ(group_id)) goto done;
        if (version >= 3 && !READ(layer_id)) goto done;
        if (version >= 4 && !READ(registry_id)) goto done;
        if (!READ(bitdata)) goto done;

        if (id == BLOCK_AIR || id == INVALID_BLOCK_ID) {
            blocks[i] = _fBlockFromId(BLOCK_AIR);
            continue;
        }
        if (id >= available_blocks || registry_id == UINT32_MAX) {
            TraceLog(LOG_ERROR, "Invalid block #%d: id=%d; registry_id=%d", i, id, registry_id);
            goto done;
        }

        struct fblock block = _fBlockFromId(id);
        block.layer_id = layer_id;
        block.registry_id = registry_id;
        block.base.block_x = x;
        block.base.block_y = y;
        if (version >= 4 || width == UINT16_MAX) _fBlockRecoverBitfield(&block, bitdata);

        if (version < 4) {
            if (entries_loaded == LEVEL_MAX_NBT_TAGS / 2) goto done;
            nbt_tag_t *root = nbt_new_tag_compound();
            nbt_tag_t *group = nbt_new_tag_short(group_id);
            nbt_set_tag_name_easy(group, "gid");
            nbt_tag_compound_append(root, group);
            block.registry_id = entries_loaded + 1;
            struct flevel_registry_entry *entry = malloc(sizeof(*entry));
            if (!entry) { nbt_free_tag(root); goto done; }
            *entry = (struct flevel_registry_entry){block.registry_id, root, 1};
            entries[entries_loaded++] = entry;
            block.linked_reg = entry;
        }
        if (block.registry_id > last_entry_id) last_entry_id = block.registry_id;
        blocks[i] = block;
    }

    if (version == LEVEL_FORMAT_VERSION) {
        uint32_t count;
        if (!READ(count) || count > LEVEL_MAX_BLOCKS ||
            count > (unsigned long)remaining / 12) goto done;
        if (count) {
            entries = calloc(count, sizeof(*entries));
            if (!entries) goto done;
        }
        entry_count = count;

        unsigned int tags_left = LEVEL_MAX_NBT_TAGS;
        for (uint32_t i = 0; i < count; i++) {
            uint32_t id, bytes;
            if (!READ(id) || !READ(bytes) || id == 0 || id == UINT32_MAX ||
                bytes < 4 || bytes > LEVEL_MAX_NBT_BYTES || bytes > (unsigned long)remaining) goto done;

            uint8_t *data = malloc(bytes);
            if (!data) goto done;
            nbt_tag_t *root = NULL;
            if (_fLevelRead(file, &remaining, data, bytes)) {
                // The bundled libnbt decoder requires a fully validated buffer.
                struct level_nbt_cursor cursor = {data + 1, bytes - 1, tags_left};
                if (data[0] == NBT_TYPE_COMPOUND &&
                    _fLevelNbtCheckTag(&cursor, NBT_TYPE_COMPOUND, true, 0) &&
                    cursor.remaining == 0) {
                    nbt__read_stream_t stream = {.buffer = data};
                    root = nbt__parse(&stream, 1, NBT_NO_OVERRIDE);
                    tags_left = cursor.tags_left;
                }
            }
            free(data);
            if (!root) goto done;
            struct flevel_registry_entry *entry = malloc(sizeof(*entry));
            if (!entry) { nbt_free_tag(root); goto done; }
            *entry = (struct flevel_registry_entry){id, root, 1};
            entries[entries_loaded++] = entry;
        }
        if (remaining != 0) goto done;
        if (count > 1) qsort(entries, count, sizeof(*entries), _fLevelCompareEntries);
        for (uint32_t i = 1; i < count; i++) {
            if (entries[i - 1]->id == entries[i]->id) goto done;
        }
    } else if (version == 4) {
        // The v4 registry format is obsolete. Preserve the block data, as before.
        uint32_t count;
        if (!READ(count)) goto done;
    } else {
        if (remaining != 0) goto done;
        entry_count = objects;
    }
#undef READ

    if (version == LEVEL_FORMAT_VERSION && entries_loaded) {
        for (uint32_t i = 0; i < objects; i++) {
            if (!blocks[i].registry_id) continue;
            const struct flevel_registry_entry key = {.id = blocks[i].registry_id};
            const struct flevel_registry_entry *key_ptr = &key;
            struct flevel_registry_entry **found = bsearch(&key_ptr, entries, entries_loaded,
                                                           sizeof(*entries), _fLevelCompareEntries);
            if (found) blocks[i].linked_reg = *found;
        }
    }


    level = _fLevelCreate(__state.tilemap, (IVector2){28, 4});
    if (!level) goto done;
    level->width = width;
    level->height = height;
    level->data_size = objects;
    level->objects = blocks;
    level->block_entries->objects = entries;
    level->block_entries->len = entries_loaded;
    level->block_entries->current_index = entries_loaded;
    level->block_entries->alloc_len = entry_count;
    if (entries_loaded && entries[entries_loaded - 1]->id > last_entry_id) {
        last_entry_id = entries[entries_loaded - 1]->id;
    }
    level->last_entry_id = last_entry_id;
    level->level_source = LEVEL_SOURCE_FILE;
    _fLevelLoadProcessor(level);

done:
    fclose(file);
    if (!level) {
        for (unsigned int i = 0; i < entries_loaded; i++) {
            nbt_free_tag(entries[i]->entry);
            free(entries[i]);
        }
        free(entries);
        free(blocks);
        TraceLog(LOG_ERROR, "Could not load level %s", filename);
    } else {
        _fLevelLightSourceLoad(level);
    }
    return level;
}

struct flevel* _fLevelLoadFromFileSelector(const char* filename) {
    struct flevel *ret = NULL;

    if (!filename) {
        TraceLog(LOG_INFO, "User aborted file selection");

        if (__state.current_level != NULL) {
            TraceLog(LOG_INFO, "Opening already loaded level (%p)", __state.current_level);
            ret = __state.current_level;
        } else {
            TraceLog(LOG_INFO, "Opening template level");
            ret = _fLevelLoadTest(__state.tilemap, (IVector2){ 28, 4 });
            _fLevelLightSourceLoad(ret);
        }
    } else {
        TraceLog(LOG_INFO, "Opening chosen level");
        struct flevel *ref = _fLevelLoadFromFile(filename);
        if (!ref) {
            TraceLog(LOG_INFO, "Could not open level. Opening template level");
            _fNotifMgrSend(_fTranslationGetString("notification.level.load_failed"));
            ret = _fLevelLoadTest(__state.tilemap, (IVector2){ 28, 4 });
            _fLevelLightSourceLoad(ret);
        }
        else {
            TraceLog(LOG_INFO, "Opening chosen level");

            ret = ref;
        }
    }

    if (!ret) {
        TraceLog(LOG_INFO, "Could not open level because of unknown reasons");
        _fNotifMgrSend(_fTranslationGetString("notification.level.load_failed"));
    } else {
        ret->hitboxes = _fLevelGetHitboxes(ret);
    }

    return ret;
}
