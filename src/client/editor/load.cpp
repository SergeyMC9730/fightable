
//          Sergei Baigerov 2024 - 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <fightable/editor.hpp>
#include <fightable/editor.h>
#include <fightable/state.h>
#include <fightable/camera.h>
#include <fightable/renderer.h>
#include <fightable/storage.h>
#include <fightable/intro.h>
#include <filesystem>

void _fEditorFinishEditorInit(feditor *editor, flevel *lvl) {
    if (!lvl) {
        _fEditorRequestExit(editor);
        return;
    }

    _fLevelUnloadProcessor(lvl);

    if (lvl != __state.current_level && __state.current_level) {
        unsigned char src = __state.current_level->level_source;
        _fLevelDestroy(__state.current_level, 1, (src != LEVEL_SOURCE_EDITOR), (src != LEVEL_SOURCE_EDITOR));
        __state.current_level = NULL;
    }

    editor->level = lvl;

    __state.current_level = editor->level;
    __state.current_level->level_source = LEVEL_SOURCE_EDITOR;

    editor->level->camera_size = {__state.framebuffer.texture.width, __state.framebuffer.texture.height};
    editor->select_block_label = _fTextRenderGradientV(&__state.text_manager, "Select Block", WHITE, BLUE, 1);
    if (lvl->data_size) {
        editor->render_objects.assign(lvl->objects, lvl->objects + lvl->data_size);
    }
    MemFree(lvl->objects);
    lvl->objects = editor->render_objects.data();

    for (const fblock &obj : editor->render_objects) {
        while (editor->objects.size() < (obj.layer_id + 1)) {
            editor->objects.push_back({});
        }

        editor->objects[obj.layer_id][obj.base.block_x][obj.base.block_y] = obj;
    }
    if (editor->objects.empty()) editor->objects.resize(1);

    editor->block_listing = _fBlockGetAvailable();

    editor->should_display_sidebar = 1;
    editor->should_playback = 0;
    editor->should_process_interactions = 1;

    struct fslider slider = {0};
    slider.tint = BLUE;
    slider.scaling = UI_SCALE;
    slider.rect = RLRectangle{10, 10, 30, 4};
    slider.movable_width = 4.f;

    editor->test_slider = slider;

    TraceLog(LOG_INFO, "Loaded %ld objects (%ld)", editor->render_objects.size(), editor->objects.size());
    TraceLog(LOG_INFO, "Viewable area: %d:%d virtual pixels", editor->level->camera_size.x, editor->level->camera_size.y);

    __state.sound_engine.do_not_shake = 1;

    __state.current_ui_menu = UI_MENU_EDITOR;

    _fAudioFxSlideVolume(&__state.sound_engine, __state.config.volume_slider.progress, 0.5f);

    editor->object_name_label = _fTextInstanceCreateWithTextMan("None", &__state.text_manager);
    _fTextInstanceSetMaxWidth(editor->object_name_label, _fTextMeasure(&__state.text_manager, "AAAAA").x);
}

void _fEditorOnFileSelected(struct nt_file_selector_menu *ctx, const char *path) {
    feditor *editor = __state.current_editor;
    struct flevel *lvl = _fLevelLoadFromFileSelector(path);

    const char *storage = _fStorageGetWritable();
    if (path && storage && lvl && lvl->level_source == LEVEL_SOURCE_FILE) {
        // Saves in the writable root can be reopened and saved in place.
        // Bundled levels and other files are treated as templates.
        std::error_code error;
        const auto selected = std::filesystem::canonical(path, error);
        if (!error) {
            const auto writable = std::filesystem::canonical(storage, error);
            if (!error && selected.parent_path() == writable) editor->save_path = selected.string();
        }
    }

    _fEditorFinishEditorInit(editor, lvl);
    _fCloseFileSelector();
}

struct feditor *_fEditorCreateExt(unsigned char with_file_dialog) {
    feditor *editor = new feditor;

    editor->should_process_interactions = 1;
    editor->should_display_sidebar = 1;
    editor->should_playback = 1;
    editor->should_display_selector = 0;
    editor->f1_lock = 0;
    editor->swipe_enabled = 0;
    editor->held_previosly = 0;
    editor->hp1 = 0;

    editor->current_block_id = 0;
    editor->current_layer = -1;

    editor->camera = _fCameraLoadDefault();

    __state.current_editor = editor;
    // editor->camera.target.x = 261340;

    if (with_file_dialog || !__state.current_level) {
        _fOpenFileSelector(_fStorageGetWritable(), _fEditorOnFileSelected);
    } else {
        _fEditorFinishEditorInit(editor, __state.current_level);
    }

    return editor;
}

struct feditor *_fEditorCreate() {
    return _fEditorCreateExt(1);
}

void _fEditorStart(unsigned char with_file_dialog) {
    _fAudioStop(&__state.sound_engine);
    __state.intro_can_continue = 1;
    __state.menu_block_ui = 1;

#ifdef TARGET_ANDROID
    _fEditorFitAndroidSafeArea(_fEditorCreateExt(with_file_dialog));
#else
    const RenderTexture2D menu_framebuffer = __state.framebuffer;
    const RenderTexture2D menu_overlay = __state.overlay_framebuffer;
    const Vector2 window = {(float)GetScreenWidth(), (float)GetScreenHeight()};

    Vector2 dpi = GetWindowScaleDPI();
    const int width = menu_overlay.texture.width + __state.editor_size.x / dpi.x;
    const int height = menu_overlay.texture.height + __state.editor_size.y / dpi.y;
    RenderTexture2D framebuffer = LoadRenderTexture(width / UI_SCALE, height / UI_SCALE);
    RenderTexture2D overlay = LoadRenderTexture(width, height);

    bool resized = IsRenderTextureValid(framebuffer) && IsRenderTextureValid(overlay);
    if (resized) {
        __state.framebuffer = framebuffer;
        __state.overlay_framebuffer = overlay;
        if (!IsWindowFullscreen()) {
            SetWindowSize(window.x + __state.editor_size.x, window.y + __state.editor_size.y);
        }
    } else {
        UnloadRenderTexture(framebuffer);
        UnloadRenderTexture(overlay);
        TraceLog(LOG_WARNING, "Could not resize editor render targets");
    }

    feditor *editor = _fEditorCreateExt(with_file_dialog);
    if (resized) {
        editor->menu_framebuffer = menu_framebuffer;
        editor->menu_overlay = menu_overlay;
        editor->menu_window_size = window;
    }
#endif
}

#ifdef TARGET_ANDROID
void _fEditorFitAndroidSafeArea(feditor *editor) {
    const RLRectangle area = __state.presentation_area;
    if (!editor || area.width <= 0 || area.height <= 0) return;

    const RenderTexture2D previous_framebuffer = __state.framebuffer;
    const RenderTexture2D previous_overlay = __state.overlay_framebuffer;
    const int height = previous_framebuffer.texture.height;
    const int width = (int)(height * area.width / area.height);
    if (width <= 0 || width == previous_framebuffer.texture.width) return;

    RenderTexture2D framebuffer = LoadRenderTexture(width, height);
    RenderTexture2D overlay = LoadRenderTexture(width * UI_SCALE, height * UI_SCALE);
    if (!IsRenderTextureValid(framebuffer) || !IsRenderTextureValid(overlay)) {
        UnloadRenderTexture(framebuffer);
        UnloadRenderTexture(overlay);
        return;
    }

    if (!editor->menu_framebuffer.id) {
        editor->menu_framebuffer = previous_framebuffer;
        editor->menu_overlay = previous_overlay;
    } else {
        UnloadRenderTexture(previous_framebuffer);
        UnloadRenderTexture(previous_overlay);
    }
    __state.framebuffer = framebuffer;
    __state.overlay_framebuffer = overlay;
    if (editor->level) editor->level->camera_size = {width, height};
    if (editor->filename_input) {
        editor->filename_input->box.x += (width / 2 - previous_framebuffer.texture.width / 2) * (float)UI_SCALE;
    }
}
#endif

void _fEditorDestroy(feditor *editor) {
    if (!editor) return;

    _fTextInputDestroy(editor->filename_input);
    UnloadTexture(editor->select_block_label);
    if (editor->level) {
        flevel *level = editor->level;
        _fLevelUnloadProcessor(level);
        if (level->entities) {
            for (unsigned int i = 0; i < level->entities->len; ++i) {
                fentity *entity = level->entities->objects[i];
                if (entity) {
                    entity->cleanup(entity);
                    MemFree(entity);
                }
            }
        }
        MemFree(level->hitboxes);
        if (__state.current_level == level) __state.current_level = nullptr;
        _fLevelDestroy(level, 1, 0, 1);
    }
    if (editor->menu_framebuffer.id) {
        UnloadRenderTexture(editor->menu_framebuffer);
        UnloadRenderTexture(editor->menu_overlay);
    }
    __state.current_editor = nullptr;
    delete editor;
}

void _fEditorLeave(void *user) {
    auto *editor = static_cast<feditor *>(user);
    if (editor->menu_framebuffer.id) {
        UnloadRenderTexture(__state.framebuffer);
        UnloadRenderTexture(__state.overlay_framebuffer);
        __state.framebuffer = editor->menu_framebuffer;
        __state.overlay_framebuffer = editor->menu_overlay;
        editor->menu_framebuffer = {};
        editor->menu_overlay = {};
#ifndef TARGET_ANDROID
        if (!IsWindowFullscreen()) {
            SetWindowSize(editor->menu_window_size.x, editor->menu_window_size.y);
        }
#endif
    }
    _fEditorDestroy(editor);
    __state.intro_can_continue = 0;
    __state.current_ui_menu = UI_MENU_MAIN;
    __state.menu_state = INTRO_MENU_BASE_SELECTOR;
    __state.menu_perform_move = 0;
    __state.menu_cur_x = 0;
    __state.menu_block_ui = 0;
    __state.song_id = -1;
    __state.display_test_midground = 0;
    __state.sound_engine.do_not_shake = 0;
    _fGfxStopDamageOverlay();
    _fIntroLoadMusic();
    _fIntroGfxInit();
    _fIntroGfxEnable();
}

void _fEditorRequestExit(feditor *editor) {
    // The active render targets can be released after both layers are drawn.
    renderer_event_t event = {};
    event.callback = _fEditorLeave;
    event.user = editor;
    _fSchedulePostDrawFunc(event);
}
