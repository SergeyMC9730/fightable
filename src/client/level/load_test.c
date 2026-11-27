
//          Sergei Baigerov 2024 - 2025.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <fightable/level.h>
#include <fightable/camera.h>
#include <fightable/tilemap.h>
#include <fightable/block.h>
#include <fightable/pthread_compat.h>
#include <fightable/block_library.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

struct flevel *_fLevelCreate(struct ftilemap *tilemap, IVector2 background_tile) {
    if (!tilemap) return NULL;
    struct flevel *level = calloc(1, sizeof(*level));
    if (!level) return NULL;

    level->tilemap = tilemap;
    level->camera = _fCameraLoadDefault();
    level->camera_size = (IVector2){32 * tilemap->tile_size.x, 8 * tilemap->tile_size.y};
    level->block_entries = RSBCreateArray_lre();
    level->background_tile = _fTilemapExportTile(tilemap, background_tile);
    SetTextureWrap(level->background_tile, TEXTURE_WRAP_REPEAT);
    level->tps = 50.f;
    return level;
}

struct flevel *_fLevelLoadTest(struct ftilemap *tilemap, IVector2 background_tile) {
    struct flevel *level = _fLevelCreate(tilemap, background_tile);
    if (!level) return NULL;

    level->width = 32;
    level->height = 8;
    level->data_size = level->width * level->height + 1;
    level->objects = calloc(level->data_size, sizeof(*level->objects));
    if (!level->objects) {
        _fLevelDestroy(level, 1, 1, 1);
        return NULL;
    }

    struct fblock *obj = level->objects + (level->data_size - 1);
    *obj = _fBlockFromId(BLOCK_START);
    obj->base.block_x = 0;
    obj->base.block_y = -10;

    level->level_source = LEVEL_SOURCE_TEMPLATE;
    _fLevelLoadProcessor(level);
    return level;
}
