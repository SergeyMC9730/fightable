
//          Sergei Baigerov 2024 - 2025.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <fightable/state.h>
#include <fightable/intro.h>

void _fIntroMenuOnOptions() {
    if (__state.menu_block_ui) return;

    __state.menu_state = INTRO_MENU_OPTIONS;
}
