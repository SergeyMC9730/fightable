
//          Sergei Baigerov 2024 - 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <fightable/state.h>
#include <fightable/renderer.h>
#include <fightable/storage.h>
#include <fightable/notif_mgr.h>
#include <fightable/translation.h>
#include <fightable/string.h>
#include <fightable/level.h>
#include <fightable/editor.h>
#include <stdio.h>

char dbg_buffer[2048] = {};

static RLRectangle update_mouse_transform(void) {
    Texture2D texture = __state.framebuffer.texture;
    RLRectangle dest = _fGetTextureDestination(texture);
    __state.mouse_pos_offset = (Vector2){dest.x, dest.y};
    __state.window_scale = dest.height / texture.height;
    return dest;
}

unsigned char _fLoaderDraw() {
    Vector2 actual_sz = (Vector2){GetRenderWidth(), GetRenderHeight()};

    __state.base_game_size = actual_sz;
#ifdef TARGET_ANDROID
    __state.presentation_area = _fAndroidGetSafeArea(actual_sz);
#else
    __state.presentation_area = (RLRectangle){0, 0, actual_sz.x, actual_sz.y};
#endif

    _fAudioUpdateRaylibSounds(&__state.sound_engine);
    _fAudioFxUpdate(&__state.sound_engine);
    _fGfxUpdate(&__state.gfx);

#ifdef TARGET_ANDROID
    _fEditorFitAndroidSafeArea(__state.current_editor);
    update_mouse_transform();
#endif
    __state.gui_render_offset.x = __state.gfx.shake_v.x;
    __state.gui_render_offset.y = __state.gfx.shake_v.y;

    if (IsKeyPressed(KEY_G)) {
        // _fGfxShake(&__state.gfx, 4.f);
        _fGfxFadeInOut(&__state.gfx, BLACK, BLANK, 0.5f);
    }
    if (IsKeyPressed(KEY_F)) {
        _fOpenFileSelector(_fStorageGetWritable(), NULL);
    }
    if (IsKeyPressed(KEY_J)) {
        // const char *storage = _fStorageGetWritable();
        time_t tm = time(0);
        char *path = _fCopyString(TextFormat("scr_%ld.png", tm));

        TakeScreenshot(path);

        char *fmt = _fCopyString(TextFormat("%s%s", _fTranslationGetString("notification.editor.saved"), path));
        _fNotifMgrSend(fmt);

        free(path);
        free(fmt);
    }

    BeginTextureModeStacked(__state.framebuffer);

    _fDraw();
    _fAssistantClippyUpdate(&__state.clippy);
    _fAssistantClippyDraw(&__state.clippy);

    if (IsKeyPressed(KEY_F3)) {
        __state.show_debug_info = !__state.show_debug_info;
    }

    _fGfxDrawDamageOverlay();

    EndTextureModeStacked();

    BeginTextureModeStacked(__state.overlay_framebuffer);
    ClearBackground(BLANK);
    _fSchedulerIterateOverlays();
    _fTranslationRender();
    _fNotifMgrUpdate();
    EndTextureModeStacked();

    ClearBackground(BLACK);

    RLRectangle dest = update_mouse_transform();
    RLRectangle area = __state.presentation_area;
#ifdef TARGET_ANDROID
    BeginScissorMode(area.x, area.y, area.width, area.height);
#endif

    {
        RLRectangle source = (RLRectangle){ 0, 0, (float)__state.framebuffer.texture.width, (float)-__state.framebuffer.texture.height };

        DrawTexturePro(__state.framebuffer.texture, source, dest, (Vector2){0, 0}, 0.f, WHITE);
    }

    {
        RLRectangle source = (RLRectangle){ 0, 0, (float)__state.overlay_framebuffer.texture.width, (float)-__state.overlay_framebuffer.texture.height };
        RLRectangle dest = _fGetTextureDestination(__state.overlay_framebuffer.texture);

        DrawTexturePro(__state.overlay_framebuffer.texture, source, dest, (Vector2){0, 0}, 0.f, WHITE);
    }

    _fGfxDraw(&__state.gfx);

    if (__state.show_debug_info && !__state.current_search_menu) {
        DrawFPS(area.x + 32, area.y + 8);

        const char *tps_warn = "TPS OK";
        if (__state.current_level) {
            if (__state.world_tick_time > (1000.f / (float)__state.current_level->tps)) {
                tps_warn = "TPS ERROR: TPS SLOWDOWN";
            }
        }

        snprintf(dbg_buffer, 2048, "   offset: %d\n   ui scale: %f\n   window scale: %f\n   mus time: %f\n   playing: %s\n   song stage: %d\n   song id: %d\n   render area: %d:%d (%d:%d tiles)\n   gpu time: %fms\n   timer: %f\n   timer2: %f\n   shake data: %f %f\n   tick length: %f ms\n   (%s)\n   entities: %ld",
            (int)dest.x,
            (float)UI_SCALE,
            (float)__state.window_scale,
            (float)_fAudioGetPlayTime(&__state.sound_engine),
            _fAudioGetSongName(&__state.sound_engine),
            __state.title_song_stage,
            (int)__state.song_id,
            __state.framebuffer.texture.width, __state.framebuffer.texture.height,
            __state.framebuffer.texture.width / __state.tilemap->tile_size.x, __state.framebuffer.texture.height / __state.tilemap->tile_size.y,
            __state.cuda_time,
            __state.damage_overlay_timer,
            __state.damage_overlay_timer2,
            __state.gui_render_offset.x,
            __state.gui_render_offset.y,
            (__state.world_tick_time), tps_warn,
            (__state.current_level && __state.current_level->entities) ? __state.current_level->entities->len : (long)0
        );

        RlDrawText(dbg_buffer, area.x + 8, area.y + 32, 20, RED);
    }

#ifdef TARGET_ANDROID
    EndScissorMode();
#endif
    _fSchedulerIteratePostDraws();

    __state.frames_rendered++;
    __state.time = GetTime();

    return !WindowShouldClose();
}
