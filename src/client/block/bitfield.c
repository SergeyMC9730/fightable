
//          Sergei Baigerov 2024 - 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <fightable/block.h>

void _fBlockRecoverBitfield(struct fblock* block, unsigned char original) {
    // block->bits.is_start_pos    = (original >> 0) & 0x01;
    // block->bits.singular        = (original >> 1) & 0x01;
    // block->bits.passable        = (original >> 2) & 0x01;
    // block->bits.subgrid_active  = (original >> 3) & 0x01;
    // block->bits.dangerous       = (original >> 4) & 0x01;
    // block->bits.__reserved__    = (original >> 5) & 0x07;
    block->bits = *(fblock_bitfields*)&original;
}
unsigned char _fBlockGetBitfield(struct fblock* block) {
//     unsigned char b = 0;
//
//     b |= block->bits.is_start_pos << 0;
//     b |= block->bits.singular << 1;
//     b |= block->bits.passable << 2;
//     b |= block->bits.subgrid_active << 3;
//     b |= block->bits.dangerous << 4;
//     b |= block->bits.__reserved__ << 5;

    return *(unsigned char*)&block->bits;
}
