
//          Sergei Baigerov 2024 - 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <fightable/block.h>

#define MAX_BLOCKS 256

static struct fblock __blocks[MAX_BLOCKS];
static struct fblock_meta __block_metas[MAX_BLOCKS];
static short __block_order[MAX_BLOCKS];
static int __blocks_total = 0;
static struct fblock_listing __block_listing = {__blocks, __block_metas, __block_order};

#define B (fblock_bitfields)

// returns block id
int _fBlockCreateEntry(
    unsigned short order, unsigned char tile_x, unsigned char tile_y,
    const char *name, fblock_bitfields bitfields,
    short parent_id, unsigned char light_level)
{
    if (__blocks_total >= MAX_BLOCKS) return -1;
    int free_id = __blocks_total;

    fblock *block = __blocks + free_id;
    fblock_meta *meta =__block_metas + free_id;

    __blocks_total++;
    __block_listing.total = __blocks_total;

    block->base.tile_x = tile_x;
    block->base.tile_y = tile_y;
    block->id = free_id;
    block->bits = bitfields;
    meta->name = name;
    meta->light_level = light_level;
    if (parent_id >= 0) {
        meta->parent_id = parent_id;
        __block_metas[parent_id].is_metaobject = 1;
    }
    __block_order[free_id] = order;

    return free_id;
}

int _fBlockInitTable() {
    static int initialized;
    if (initialized) return __blocks_total;

    _fBlockCreateEntry(0, 40, 7, "Air", B{.passable = 1}, -1, 0);
    _fBlockCreateEntry(1, 13, 0, "Grass", B{0}, -1, 0);
    _fBlockCreateEntry(2, 14, 0, "Grass", B{0}, -1, 0);
    _fBlockCreateEntry(3, 14, 1, "Grass", B{0}, 2, 0);
    _fBlockCreateEntry(4, 13, 2, "Grass", B{0}, 2, 0);
    _fBlockCreateEntry(5, 11, 2, "Grass", B{0}, -1, 0);
    _fBlockCreateEntry(6, 17, 0, "Grass", B{0}, -1, 0);
    _fBlockCreateEntry(7, 17, 1, "Grass", B{0}, 6, 0);
    _fBlockCreateEntry(8, 17, 2, "Grass", B{0}, 6, 0);
    _fBlockCreateEntry(9, 11, 5, "Grass", B{0}, -1, 0);
    _fBlockCreateEntry(10, 12, 5, "Grass", B{0}, 9, 0);
    _fBlockCreateEntry(11, 13, 5, "Grass", B{0}, 9, 0);
    _fBlockCreateEntry(12, 16, 4, "Grass", B{0}, -1, 0);
    _fBlockCreateEntry(13, 22, 4, "Grass", B{0}, -1, 0);
    _fBlockCreateEntry(14, 23, 4, "Grass", B{0}, 13, 0);
    _fBlockCreateEntry(15, 24, 4, "Grass", B{0}, 13, 0);
    _fBlockCreateEntry(16, 25, 4, "Grass", B{0}, -1, 0);
    _fBlockCreateEntry(17, 26, 4, "Grass", B{0}, 16, 0);
    _fBlockCreateEntry(18, 27, 4, "Grass", B{0}, 16, 0);
    _fBlockCreateEntry(19, 15, 0, "Dirt", B{0}, -1, 0);
    _fBlockCreateEntry(20, 16, 0, "Dirt", B{0}, 19, 0);
    _fBlockCreateEntry(21, 18, 0, "Dirt", B{0}, -1, 0);
    _fBlockCreateEntry(22, 19, 0, "Dirt", B{0}, -1, 0);
    _fBlockCreateEntry(23, 15, 1, "Dirt", B{0}, 19, 0);
    _fBlockCreateEntry(24, 18, 1, "Dirt", B{0}, 21, 0);
    _fBlockCreateEntry(25, 19, 1, "Dirt", B{0}, 22, 0);
    _fBlockCreateEntry(26, 14, 2, "Dirt", B{0}, 19, 0);
    _fBlockCreateEntry(27, 18, 2, "Dirt", B{0}, 22, 0);
    _fBlockCreateEntry(28, 13, 4, "Dirt", B{.passable = 1}, -1, 0);
    _fBlockCreateEntry(29, 14, 4, "Dirt", B{.passable = 1}, 28, 0);
    _fBlockCreateEntry(30, 15, 4, "Dirt", B{.passable = 1}, 28, 0);
    _fBlockCreateEntry(31, 17, 4, "Dirt", B{0}, -1, 0);
    _fBlockCreateEntry(32, 18, 4, "Dirt", B{0}, 31, 0);
    _fBlockCreateEntry(33, 19, 4, "Dirt", B{0}, 31, 0);
    _fBlockCreateEntry(34, 20, 4, "Dirt", B{0}, 31, 0);
    _fBlockCreateEntry(35, 21, 4, "Dirt", B{0}, 31, 0);
    _fBlockCreateEntry(36, 16, 1, "Start Pos", B{.passable = 1, .is_start_pos = 1}, -1, 0);
    _fBlockCreateEntry(37, 28, 4, "Background 1", B{.passable = 1}, -1, 0);
    _fBlockCreateEntry(38, 34, 1, "Black", B{.passable = 1}, -1, 0);
    _fBlockCreateEntry(39, 11, 0, "White", B{.passable = 1}, -1, 0);
    _fBlockCreateEntry(40, 21, 1, "Stone", B{0}, -1, 0);
    _fBlockCreateEntry(41, 21, 0, "Stone", B{0}, 40, 0);
    _fBlockCreateEntry(42, 22, 0, "Stone", B{0}, 40, 0);
    _fBlockCreateEntry(43, 23, 0, "Stone", B{0}, 40, 0);
    _fBlockCreateEntry(44, 24, 0, "Stone", B{0}, 40, 0);
    _fBlockCreateEntry(45, 25, 0, "Stone", B{0}, 40, 0);
    _fBlockCreateEntry(46, 26, 0, "Stone", B{0}, 40, 0);
    _fBlockCreateEntry(47, 22, 1, "Magma", B{.dangerous = 1}, -1, 24);
    _fBlockCreateEntry(48, 25, 2, "Darkstone", B{0}, -1, 0);
    _fBlockCreateEntry(49, 19, 2, "Darkstone", B{0}, 48, 0);
    _fBlockCreateEntry(50, 20, 2, "Darkstone", B{0}, 48, 0);
    _fBlockCreateEntry(51, 21, 2, "Darkstone", B{0}, 48, 0);
    _fBlockCreateEntry(52, 22, 2, "Darkstone", B{0}, 48, 0);
    _fBlockCreateEntry(53, 23, 2, "Darkstone", B{0}, 48, 0);
    _fBlockCreateEntry(54, 24, 2, "Darkstone", B{0}, 48, 0);
    _fBlockCreateEntry(55, 20, 1, "Planks", B{0}, -1, 0);
    _fBlockCreateEntry(56, 20, 0, "Planks", B{0}, -1, 0);
    _fBlockCreateEntry(57, 27, 0, "Planks", B{0}, -1, 0);
    _fBlockCreateEntry(58, 28, 2, "Asphalt", B{0}, -1, 0);
    _fBlockCreateEntry(59, 28, 0, "Asphalt", B{0}, -1, 0);
    _fBlockCreateEntry(60, 29, 0, "Asphalt", B{0}, -1, 0);
    _fBlockCreateEntry(61, 30, 0, "Asphalt", B{0}, -1, 0);
    _fBlockCreateEntry(62, 27, 1, "Asphalt", B{0}, -1, 0);
    _fBlockCreateEntry(63, 28, 1, "Asphalt", B{0}, -1, 0);
    _fBlockCreateEntry(64, 29, 1, "Asphalt", B{0}, -1, 0);
    _fBlockCreateEntry(65, 30, 1, "Asphalt", B{0}, -1, 0);
    _fBlockCreateEntry(66, 28, 3, "Asphalt", B{0}, -1, 0);
    _fBlockCreateEntry(67, 30, 3, "Bush", B{.passable = 1}, -1, 0);
    _fBlockCreateEntry(68, 30, 2, "Bush", B{.passable = 1}, 67, 0);
    _fBlockCreateEntry(69, 14, 3, "Chain", B{0}, -1, 0);
    _fBlockCreateEntry(70, 29, 3, "Lamp", B{0}, -1, 96);
    _fBlockCreateEntry(71, 29, 2, "Lamp", B{0}, -1, 96);
    _fBlockCreateEntry(72, 11, 3, "Grass", B{0}, -1, 0);
    _fBlockCreateEntry(73, 12, 3, "Grass", B{0}, 72, 0);
    _fBlockCreateEntry(74, 13, 3, "Grass", B{0}, 72, 0);
    _fBlockCreateEntry(75, 15, 3, "Grass", B{0}, -1, 0);
    _fBlockCreateEntry(76, 19, 3, "Grass", B{0}, -1, 0);
    _fBlockCreateEntry(77, 20, 3, "Grass", B{0}, 76, 0);
    _fBlockCreateEntry(78, 21, 3, "Grass", B{0}, 76, 0);
    _fBlockCreateEntry(79, 16, 3, "Dirt", B{0}, -1, 0);
    _fBlockCreateEntry(80, 17, 3, "Dirt", B{0}, 79, 0);
    _fBlockCreateEntry(81, 18, 3, "Dirt", B{0}, 79, 0);
    _fBlockCreateEntry(82, 22, 3, "Dirt", B{.passable = 1}, -1, 0);
    _fBlockCreateEntry(83, 23, 3, "Dirt", B{.passable = 1}, 82, 0);
    _fBlockCreateEntry(84, 24, 3, "Dirt", B{.passable = 1}, 82, 0);
    _fBlockCreateEntry(85, 12, 4, "Grass", B{0}, -1, 0);
    _fBlockCreateEntry(86, 19, 1, "Planks", B{0}, -1, 0);
    _fBlockCreateEntry(87, 23, 1, "Planks", B{0}, -1, 0);
    _fBlockCreateEntry(88, 24, 1, "Planks", B{0}, -1, 0);
    _fBlockCreateEntry(89, 27, 0, "Planks", B{0}, 86, 0);
    _fBlockCreateEntry(90, 32, 0, "Top-Left Background Border", B{.passable = 1}, -1, 0);
    _fBlockCreateEntry(91, 33, 0, "Top Background Border", B{.passable = 1}, -1, 0);
    _fBlockCreateEntry(92, 32, 2, "Top-Right Background Border", B{.passable = 1}, -1, 0);
    _fBlockCreateEntry(93, 33, 3, "Right Background Border", B{.passable = 1}, -1, 0);
    _fBlockCreateEntry(94, 32, 3, "Bottom-Right Background Border", B{.passable = 1}, -1, 0);
    _fBlockCreateEntry(95, 33, 1, "Bottom Background Border", B{.passable = 1}, -1, 0);
    _fBlockCreateEntry(96, 32, 1, "Bottom-Left Background Border", B{.passable = 1}, -1, 0);
    _fBlockCreateEntry(97, 33, 2, "Left Background Border", B{.passable = 1}, -1, 0);
    _fBlockCreateEntry(98, 26, 5, "Top-Left Border Connector", B{0}, -1, 0);
    _fBlockCreateEntry(99, 20, 5, "Right Border", B{0}, -1, 0);
    _fBlockCreateEntry(100, 21, 5, "Top Border", B{0}, -1, 0);
    _fBlockCreateEntry(101, 22, 5, "Top-Right Border Connector", B{0}, -1, 0);
    _fBlockCreateEntry(102, 23, 5, "Bottom-Right Border Connector", B{0}, -1, 0);
    _fBlockCreateEntry(103, 24, 5, "Bottom Border", B{0}, -1, 0);
    _fBlockCreateEntry(104, 25, 5, "Left Border", B{0}, -1, 0);
    _fBlockCreateEntry(105, 27, 5, "Bottom-Left Border Connector", B{0}, -1, 0);
    _fBlockCreateEntry(106, 27, 2, "Brick", B{0}, -1, 0);
    _fBlockCreateEntry(107, 34, 0, "White Wool", B{0}, -1, 0);
    _fBlockCreateEntry(108, 35, 0, "Red Wool", B{0}, -1, 0);
    _fBlockCreateEntry(109, 36, 0, "Orange Wool", B{0}, -1, 0);
    _fBlockCreateEntry(110, 37, 0, "Yellow Wool", B{0}, -1, 0);
    _fBlockCreateEntry(111, 38, 0, "Green Wool", B{0}, -1, 0);
    _fBlockCreateEntry(112, 39, 0, "Cyan Wool", B{0}, -1, 0);
    _fBlockCreateEntry(113, 40, 0, "Blue Wool", B{0}, -1, 0);
    _fBlockCreateEntry(114, 38, 1, "Purple Wool", B{0}, -1, 0);
    _fBlockCreateEntry(115, 39, 1, "Pink Wool", B{0}, -1, 0);
    _fBlockCreateEntry(116, 40, 1, "Light Pink Wool", B{0}, -1, 0);
    _fBlockCreateEntry(117, 38, 2, "Gray Wool", B{0}, -1, 0);
    _fBlockCreateEntry(118, 39, 2, "Black Wool", B{0}, -1, 0);
    _fBlockCreateEntry(119, 40, 2, "Brown Wool", B{0}, -1, 0);
    _fBlockCreateEntry(120, 14, 5, "Move Trigger", B{0}, -1, 0);
    _fBlockCreateEntry(121, 31, 3, "Entity Spawner", B{.passable = 1}, -1, 0);

    initialized = 1;
    return __blocks_total;
}

struct fblock _fBlockFromId(unsigned short id) {
    if (id >= __blocks_total) {
        struct fblock empty_block = {0};

        return empty_block;
    }

    return __blocks[id];
}

unsigned short _fBlockIdFromBlock(struct fblock block) {
    for (unsigned short i = 0; i < __blocks_total; i++) {
        if (__blocks[i].base.tile_x == block.base.tile_x && __blocks[i].base.tile_y == block.base.tile_y) {
            return i;
        }
    }

    return INVALID_BLOCK_ID;
}
unsigned short _fBlockIdFromRenderable(struct frendered_object obj) {
    for (unsigned short i = 0; i < __blocks_total; i++) {
        if (__blocks[i].base.tile_x == obj.tile_x && __blocks[i].base.tile_y == obj.tile_y) {
            return i;
        }
    }

    return INVALID_BLOCK_ID;
}

struct fblock_listing *_fBlockGetAvailable() {
    return &__block_listing;
}
