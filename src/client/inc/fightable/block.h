
//          Sergei Baigerov 2024 - 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#pragma once

#include <fightable/rendered_object.h>
#include <rsb/rsb_array_gen.h>

#ifdef __cplusplus
extern "C" {
#endif

#pragma pack(push, 1)

struct flevel_registry_entry;

typedef struct fblock_meta {
    // light emit level
    unsigned char light_level;

    // constant name of the block
    // probably will be implemented differently in the future
    const char *name;

    // link to related metaobject
    unsigned short parent_id;

    unsigned char is_metaobject;
} fblock_meta;

typedef struct fblock_bitfields {
    // block is a starting position for players
    unsigned char is_start_pos : 1;
    // block is unique (only one per level)
    unsigned char singular : 1;
    // block is passable (player does not collide with it)
    unsigned char passable : 1;
    // block is being moved on subgrid (subpixel but for the block grid) level
    unsigned char subgrid_active : 1;
    // block can cause damage
    unsigned char dangerous : 1;
    // reserved for future flags
    unsigned char __reserved__ : 3;
} fblock_bitfields;

typedef struct fblock {
    // fblock is suitable for rendering
    struct frendered_object base;

    unsigned short id;

    signed char subx;
    signed char suby;

    fblock_bitfields bits;

    // registry identifier for this block
    unsigned int registry_id;
    struct flevel_registry_entry *linked_reg;
    // layer placement
    unsigned short layer_id;

} fblock;

#pragma pack(pop)

// create basic block from block id
struct fblock _fBlockFromId(unsigned short id);

#define INVALID_BLOCK_ID 0xFFFF
// get block id from block structure
unsigned short _fBlockIdFromBlock(struct fblock block);
// try to figure out block id from rendered object
unsigned short _fBlockIdFromRenderable(struct frendered_object obj);

struct fblock_listing {
    // array of available blocks
    const struct fblock *blocks;
    const struct fblock_meta *meta;
    const short *order;
    // amount of blocks
    unsigned short total;
};

// get available blocks in the game
struct fblock_listing *_fBlockGetAvailable();

int _fBlockInitTable();

// initialize bitfields from compressed 8-bit value
void _fBlockRecoverBitfield(struct fblock *block, unsigned char original);
// compress bitfields into 8-bit value
unsigned char _fBlockGetBitfield(struct fblock* block);

struct flevel;

// update block properties
void _fBlockUpdate(struct fblock* block, struct flevel* env);

RSB_ARRAY_DEF_GEN(struct fblock, _fblock);

#ifdef __cplusplus
}
#endif
