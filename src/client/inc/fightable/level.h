
//          Sergei Baigerov 2024 - 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#pragma once

#include <fightable/rendered_object.h>
#include <fightable/intvec.h>
#include <fightable/intrect.h>
#include <rsb/rsb_array_gen.h>
#include <nbt.h>

#include <pthread.h>

#define LEVEL_SOURCE_TEMPLATE   0
#define LEVEL_SOURCE_EDITOR     1
#define LEVEL_SOURCE_FILE       2

#define LEVEL_FORMAT_VERSION (uint16_t)5

#ifdef __cplusplus
extern "C" {
#endif

struct ftilemap;
struct fentity;
struct fblock;
typedef struct rsb_array__fblock rsb_array__fblock;

RSB_ARRAY_DEF_GEN(struct fentity*, _fentity);

struct flevel_light_source {
    IVector2 pos;
    Color tint;
};

struct flevel_registry_entry {
    unsigned int id;
    nbt_tag_t* entry;
    unsigned int valid;
};

struct flevel_render_cache;

RSB_ARRAY_DEF_GEN(struct flevel_light_source, _lls);
typedef struct flevel_registry_entry *flevel_registry_entry_ptr;
RSB_ARRAY_DEF_GEN(flevel_registry_entry_ptr, _lre);

struct flevel {
    struct fblock *objects;
    unsigned int data_size;
    unsigned short width;
    unsigned short height;

    Camera2D camera;
    Camera2D render_cam;
    IVector2 camera_size;

    struct ftilemap *tilemap;

    Texture2D background_tile;

    unsigned int objects_rendered;

    unsigned char in_workbench_mode : 1;
    unsigned char in_gameover_mode : 1;

    rsb_array__fentity* entities;

    RLRectangle render_crop_area;

    float gameover_time;

    float cam_rot;

    rsb_array__lls* light_sources;
    rsb_array__lre* block_entries;

    unsigned int last_entry_id;

    pthread_t block_processor_thread;
    unsigned char block_p_loaded;
    unsigned char block_p_close;
    unsigned char block_p_profile;

    unsigned char pause_world;
    float tps;

    IVector2 cam_offset;

    unsigned char level_source;

    RLRectangle *hitboxes;

    struct flevel_render_cache *render_cache;
    bool render_cache_dirty;
};

struct fLDPResult {
    unsigned char has_startpos;
};

void _fLevelDraw(struct flevel *level, IVector2 initial_pos);
struct fLDPResult _fLevelDrawPixelated(struct flevel* level, IRectangle frame);

struct flevel *_fLevelLoadTest(struct ftilemap *tilemap, IVector2 background_tile);

RLRectangle *_fLevelGetHitboxes(struct flevel *level);

struct fentity *_fLevelFindPlayer(struct flevel *level);

void _fLevelTriggerGameOver(struct flevel* level);

void _fLevelDestroyEntity(struct flevel* level, struct fentity* entity);

bool _fLevelSave(const struct flevel* level, const char* filename);

struct flevel *_fLevelCreate(struct ftilemap *tilemap, IVector2 background_tile);
struct flevel* _fLevelLoadFromFile(const char* filename);
struct flevel* _fLevelLoadFromFileSelector(const char* filename);

void _fLevelTick(struct flevel* level);
void *_fLevelDoBlockUpdate(void* level);
void _fLevelLoadProcessor(struct flevel *level);
void _fLevelUnloadProcessor(struct flevel *level);

void _fLevelDestroy(struct flevel* level, unsigned char level_allocated, unsigned char blocks_allocated, unsigned char entities_allocated);

void _fLevelLightSourceDraw(struct flevel* env, struct flevel_light_source* source);

struct flevel_registry_entry *_fLevelFindBlockEntry(struct flevel *level, unsigned int unique_block_id);
struct fblock *_fLevelBlockFromRegistry(struct flevel *level, unsigned int registry_id);

void _fLevelClearRenderCache(struct flevel *level);
void _fLevelUnloadCachedTextures(void);
bool _fLevelDrawCachedTiles(struct flevel *level, IVector2 offset, IRectangle viewport);
bool _fLevelDrawCachedMap(struct flevel *level, IRectangle frame, IVector2 *start, struct fLDPResult *result);
Color _fLevelMapColor(unsigned short id);

void _fLevelPerformBasicSpawn(struct flevel *level, unsigned char full_reset);

void _fLevelLightSourceLoad(struct flevel *level);
void _fLevelLightSourceClear(struct flevel *level);

#ifdef __cplusplus
}
#endif
