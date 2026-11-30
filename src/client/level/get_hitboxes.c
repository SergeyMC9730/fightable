
//          Sergei Baigerov 2024 - 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <fightable/level.h>
#include <fightable/tilemap.h>
#include <fightable/block.h>

RLRectangle *_fLevelGetHitboxes(struct flevel *level) {
    if (!level) return 0;

    RLRectangle *array = (RLRectangle *)MemAlloc(level->data_size * sizeof(RLRectangle));

    for (unsigned int i = 0; i < level->data_size; i++) {
        RLRectangle *ref = array + i;
        struct fblock *bref = level->objects + i;

        if (bref->bits.passable) {
            ref->width = 0;
            ref->height = 0;
            ref->x = 0;
            ref->y = 0;

            continue;
        }

        ref->width = level->tilemap->tile_size.x;
        ref->height = level->tilemap->tile_size.y;
        ref->x = bref->base.block_x * ref->width;
        ref->y = bref->base.block_y * ref->height;

        struct flevel_registry_entry *reg = bref->linked_reg;
        if (reg) {
            // __uni_print(reg->entry);
            // unitype_t *p_offsetx = __uni_find(reg->entry, "tmp_offset_x");
            // unitype_t *p_offsety = __uni_find(reg->entry, "tmp_offset_y");
            // if (p_offsetx && p_offsety) {
            //     int offsetx = *(int*)p_offsetx->p;
            //     int offsety = *(int*)p_offsety->p;

            //     ref->x += offsetx;
            //     ref->y += offsety + sin(GetTime() * 5) * 8;
            // }
        }
    }

    return array;
}
