
//          Sergei Baigerov 2024 - 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "fightable/config.h"
#include <fightable/intro.h>
#include <fightable/state.h>
#include <fightable/button.h>
#include <fightable/flags.h>
#include <fightable/level.h>
#include <fightable/slider.h>
#include <fightable/translation.h>

void _fIntroMenuProcessOptions() {
    int wxx = __state.framebuffer.texture.width;

    Color tint = WHITE;

    unsigned char btn_flag = _fButtonDrawSimple("BACK", (IVector2) { (wxx - (3 * __state.tilemap->tile_size.x)) / 2, 105 }, tint, "menu.options.back");

    if (btn_flag || IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACK)) {
        _fConfigSave(&__state.config);

        __state.menu_state = INTRO_MENU_BASE_SELECTOR;

        return;
    }

    if(_fSquareButtonDraw(&__state.config.fullscreen_btn)) {
 		int display = GetCurrentMonitor();
        if(!IsWindowFullscreen()) {
            SetWindowSize(GetMonitorWidth(display), GetMonitorHeight(display));
            ToggleFullscreen();
        } else {
            ToggleFullscreen();
            SetWindowSize(800, 600);
        }
    }

    if(_fSquareButtonDraw(&__state.config.vsync_btn)) {
        if (IsWindowState(FLAG_VSYNC_HINT)) ClearWindowState(FLAG_VSYNC_HINT);
        else SetWindowState(FLAG_VSYNC_HINT);
    }

    if (_fSquareButtonDraw(&__state.config.cached_level_renderer_btn)) {
        __state.config.cached_level_renderer = __state.config.cached_level_renderer_btn.flag;
        if (!__state.config.cached_level_renderer) {
            _fLevelUnloadCachedTextures();
        }
    }
    _fTranslationQueueTextDraw((IVector2){30, 63}, "menu.options.vsync", 0.55f, WHITE, 1);
    _fTranslationQueueTextDraw((IVector2){30, 78}, "menu.options.fullscreen", 0.55f, WHITE, 1);
    _fTranslationQueueTextDraw((IVector2){30, 93}, "menu.options.cached_terrain", 0.55f, WHITE, 1);

    _fSliderDraw(&__state.config.volume_slider);
    __state.sound_engine.volume = __state.config.volume_slider.progress;

    __state.config.fullscreen_flag = __state.config.fullscreen_btn.flag;
    __state.config.vsync_flag = __state.config.vsync_btn.flag;
}
