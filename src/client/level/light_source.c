
//          Sergei Baigerov 2024 - 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <fightable/color.h>
#include <fightable/level.h>
#include <fightable/state.h>
#include <fightable/random.h>
#include <fightable/block.h>

void _fLevelLightSourceDraw(struct flevel* env, struct flevel_light_source* source) {
	if (!env || !source) return;

    float sz = _fRandDoubleInRange(0.95, 1.01);
    Color source_color = _fMixColors(source->tint, BLANK, _fRandDoubleInRange(0.9, 1.1));

    int cx = source->pos.x + (env->tilemap->tile_size.x / 2);
    int cy = source->pos.y + (env->tilemap->tile_size.y / 2);

    DrawCircleGradient(cx, cy, sz * (float)env->tilemap->tile_size.x * 2.f, source_color, BLANK);
}

void _fLevelLightSourceLoad(struct flevel *level) {
    if (!level) return;

    if (!level->light_sources) {
        level->light_sources = RSBCreateArray_lls();
    }

    Camera2D actual_cam = level->render_cam;
    int tx = level->tilemap->tile_size.x;
    int ty = level->tilemap->tile_size.y;
    IVector2 cam_blocks = {
        (int)actual_cam.target.x / tx,
        (int)actual_cam.target.y / ty
    };
    RLRectangle area = (RLRectangle){
        (int)(-(actual_cam.target.x + (cam_blocks.x * tx))),
        (int)(-(actual_cam.target.y + (cam_blocks.y * ty))),
        level->camera_size.x,
        level->camera_size.y
    };

    struct fblock_listing *list = _fBlockGetAvailable();

    for (int i = 0; i < level->data_size; i++) {
        struct fblock *obj = level->objects + i;

        int _x = (obj->base.block_x * tx) + area.x;
        int _y = (obj->base.block_y * ty) + area.y;
        int id = obj->id;

        Color col = WHITE;
        col.a = list->meta[id].light_level;

        struct flevel_light_source source = {
            .pos = (IVector2){_x, _y},
            .tint = col
        };

        RSBAddElement_lls(level->light_sources, source);
    }
}
void _fLevelLightSourceClear(struct flevel *level) {
    if (!level) return;

    RSBClear_lls(level->light_sources);
}
