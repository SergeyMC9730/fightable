
//          Sergei Baigerov 2024 - 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#define WITH_PLACEHOLDERS

#include <fightable/editor.hpp>
#include <fightable/editor.h>
#include <fightable/state.h>
#include <fightable/camera.h>
#include <fightable/tilemap.h>
#include <fightable/block_library.h>
#include <fightable/button.h>
#include <stdio.h>
#include <cmath>
#include <algorithm>
#include <optional>
#include <fightable/renderer.h>
#include <fightable/intvec.h>
#include <fightable/player.h>
#include <fightable/rect.h>
#include <fightable/storage.h>
#include <climits>
#include <fightable/notif_mgr.h>
#include <fightable/translation.h>

#define MAX_BUTTON_PAGES 2
#define EDITOR_SIDEBAR_WIDTH 51

static void change_layer(feditor *editor, int step) {
    int layer = std::clamp(editor->current_layer + step, -1, 0xFFFF);
    if (layer == editor->current_layer) return;
    editor->current_layer = layer;
    if (layer >= 0 && editor->objects.size() <= (size_t)layer) {
        editor->objects.resize(layer + 1);
    }
    editor->render_objects_dirty = true;
}

void _fEditorDraw(struct feditor *editor) {
    if (editor->paused) {
        _fEditorDrawPause(editor);
        return;
    }

    const int sidebar_left = __state.framebuffer.texture.width - EDITOR_SIDEBAR_WIDTH;
    const int pause_x = sidebar_left - _fButtonMeasureSizeSimple("Pause") - 4;
    Vector2 mouse_pos = _fGetMousePosPix();
    const bool over_pause = !editor->should_playback &&
        CheckCollisionPointRec(mouse_pos, {(float)pause_x, 5,
                                             (float)_fButtonMeasureSizeSimple("Pause"), 7});

    if (!editor->should_playback &&
        (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACK) ||
         (over_pause && !editor->pointer_started_on_canvas && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)))) {
        editor->paused = true;
        editor->pointer_started_on_canvas = false;
        return;
    }

    std::optional<fblock> selected_object = std::nullopt;
    bool mouse_out_of_bounds = false;

    if (IsKeyDown(KEY_LEFT_SHIFT)) {
        editor->swipe_enabled = 1;
    } else if (IsKeyReleased(KEY_LEFT_SHIFT)) {
        editor->swipe_enabled = 0;
    }

    if (!editor->should_playback) {
        if (IsKeyPressed(KEY_LEFT)) change_layer(editor, -1);
        if (IsKeyPressed(KEY_RIGHT)) change_layer(editor, 1);
    }

    editor->level->in_workbench_mode = ~editor->should_playback;
    if (editor->level->in_workbench_mode) {
        editor->entities.clear();
    }

    float speed = 1.f;
    RLRectangle mobile_swipe_area = {};

    mobile_swipe_area.width = 8;
    mobile_swipe_area.height = 32;
    mobile_swipe_area.x = 4;
    mobile_swipe_area.y = __state.framebuffer.texture.height - mobile_swipe_area.height - 4;

    // printf("a\n");

    if (editor->should_process_interactions && !editor->should_display_selector) {
        float delta = GetFrameTime();

        if (IsKeyDown(KEY_RIGHT_SHIFT)) {
            speed *= 1.6f;
        }
        float delta_speed = delta * speed;

        editor->level->camera = editor->camera;
    }

    if (editor->render_objects_dirty && editor->should_process_interactions && !editor->should_display_selector) {
        editor->render_objects.clear();
        if (editor->current_layer < 0) {
            int l = 0;
            for (auto& layer : editor->objects) {
                for (auto& [x, ys] : layer) {
                    for (auto& [y, _obj] : ys) {
                        _obj.base.block_x = x;
                        _obj.base.block_y = y;
                        _obj.layer_id = l;

                        editor->render_objects.push_back(_obj);
                    }
                }

                l++;
            }
        }
        else {
            if (editor->objects.size() > (size_t)editor->current_layer) {
                for (auto& [x, ys] : editor->objects[editor->current_layer]) {
                    for (auto& [y, _obj] : ys) {
                        _obj.base.block_x = x;
                        _obj.base.block_y = y;
                        _obj.layer_id = editor->current_layer;

                        editor->render_objects.push_back(_obj);
                    }
                }
            }
        }

        editor->level->objects = editor->render_objects.data();
        editor->level->data_size = editor->render_objects.size();
        editor->level->render_cache_dirty = true;
        editor->render_objects_dirty = false;
    }

    if (!editor->should_playback) {
#ifdef TARGET_ANDROID
        editor->level->render_crop_area = {0, 0, (float)sidebar_left,
                                           (float)__state.framebuffer.texture.height};
#else
        editor->level->render_crop_area = { 0, 0, 800 / (float)UI_SCALE, 600 / (float)UI_SCALE};
#endif
    }
    else {
        editor->level->render_crop_area = { 0, 0, 0, 0 };
    }

    _fLevelDraw(editor->level, {0, 0});

    Color bouncing_color = RED;
    float v = 128.f * ((std::sin(__state.time * 3.f) / 2.f) + 0.5f) + 15.f;

    bouncing_color.a = (unsigned char)(std::max(0.f, std::min(v, 255.f)));


    Vector2 pointer_delta = GetMouseDelta();
    if (__state.ui_mode == PU_MOBILE) {
        // Raylib keeps the last Android motion delta until another touch event.
        Vector2 pointer = GetMousePosition();
        pointer_delta = IsMouseButtonPressed(MOUSE_BUTTON_LEFT) ? Vector2{} : Vector2{
            pointer.x - editor->last_pointer_position.x,
            pointer.y - editor->last_pointer_position.y
        };
        editor->last_pointer_position = pointer;
    }

    // printf("b\n");

    if (editor->should_process_interactions && !editor->should_display_selector) {
        Camera2D actual_cam = editor->level->camera;
        actual_cam.target.x = (int)actual_cam.target.x;
        actual_cam.target.y = (int)actual_cam.target.y;

        Vector2 m_world_pos = mouse_pos;

        m_world_pos.x += actual_cam.target.x;
        m_world_pos.y += actual_cam.target.y;

        // printf("pos: %f:%f\n", m_world_pos.x, m_world_pos.y);

        float tx = editor->level->tilemap->tile_size.x;
        float ty = editor->level->tilemap->tile_size.y;

        if (mouse_pos.x >= sidebar_left || mouse_pos.x < 0 || mouse_pos.y < 0 ||
            mouse_pos.y >= __state.framebuffer.texture.height || over_pause) {
            mouse_out_of_bounds = true;
        }

        Vector2 mapped_block_pos = {
            std::floor(m_world_pos.x / tx) * tx,
            std::floor(m_world_pos.y / ty) * ty,
        };

        IVector2 selected_block_pos = {
            (int)(mapped_block_pos.x / tx),
            (int)(mapped_block_pos.y / ty)
        };

        int layer_id = editor->current_layer;
        if (layer_id < 0) layer_id = 0;

        if (editor->objects[layer_id].count(selected_block_pos.x)) {
            if (editor->objects[layer_id][selected_block_pos.x].count(selected_block_pos.y)) {
                selected_object = editor->objects[layer_id][selected_block_pos.x][selected_block_pos.y];
            }
        }

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            editor->held_previosly = 0;
        }

        if (__state.ui_mode == PU_MOBILE) {
            mobile_swipe_area.height /= 2;

            DrawRectangleRounded(mobile_swipe_area, 2.f, 8.f, {253, 249, 0, 128});
            DrawRectangleRoundedLines(mobile_swipe_area, 1.f, 8.f, YELLOW);

            if (CheckCollisionPointRec(mouse_pos, mobile_swipe_area)) {
                mouse_out_of_bounds = true;

                if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                    _fEditorSwipeCurrentObjects(editor, 1.f);
                }
            }

            mobile_swipe_area.y += mobile_swipe_area.height;

            DrawRectangleRounded(mobile_swipe_area, 2.f, 8.f, {255, 64, 64, 128});
            DrawRectangleRoundedLines(mobile_swipe_area, 1.f, 8.f, RED);

            if (CheckCollisionPointRec(mouse_pos, mobile_swipe_area)) {
                mouse_out_of_bounds = true;

                if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                    _fEditorSwipeCurrentObjects(editor, -1.f);
                }
            }
        }
        if(selected_object.has_value() && IsKeyPressed(KEY_DELETE)) {
            _fEditorPlaceBlock(editor, BLOCK_AIR, selected_block_pos);
        }
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT && !mouse_out_of_bounds && editor->in_edit_mode && editor->swipe_enabled)) {
            editor->edit_selection = {m_world_pos.x, m_world_pos.y, 1, 1};
        }
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            editor->pointer_started_on_canvas = !mouse_out_of_bounds;
        }
        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) && editor->pointer_started_on_canvas) {
            if (editor->in_edit_mode && editor->swipe_enabled) {
                Vector2 mdelta = pointer_delta;

                if (mdelta.x != 0.f || mdelta.y != 0.f) {
                    editor->held_previosly = 1;
                }

                mdelta.x /= __state.window_scale / speed;
                mdelta.y /= __state.window_scale / speed;

                editor->edit_selection.width += mdelta.x;
                editor->edit_selection.height += mdelta.y;
            } else {
                // editor->edit_selection = {m_world_pos.x, m_world_pos.y, 0, 0};

                if (editor->swipe_enabled) {
                    _fEditorPlaceBlock(editor, editor->current_block_id, selected_block_pos);
                } else {
                    Vector2 mdelta = pointer_delta;

                    if (mdelta.x != 0.f || mdelta.y != 0.f) {
                        editor->held_previosly = 1;
                    }

                    mdelta.x /= __state.window_scale / speed;
                    mdelta.y /= __state.window_scale / speed;

                    editor->camera.target.x -= mdelta.x;
                    editor->camera.target.y -= mdelta.y;
                }
            }
        }
        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT) && editor->pointer_started_on_canvas &&
            !editor->swipe_enabled && !editor->held_previosly && !mouse_out_of_bounds) {
            _fEditorPlaceBlock(editor, editor->current_block_id, selected_block_pos);
        }
        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) editor->pointer_started_on_canvas = false;

        {
            BeginMode2DStacked(actual_cam);

            if (!mouse_out_of_bounds) {
                DrawRectangleV(mapped_block_pos, {tx, ty}, bouncing_color);
            }
            // DrawPixel(mouse_pos.x, mouse_pos.y, RED);

#define MAX_BLOCK_AREA ((0xFFFF + 1) * 8)

            DrawRectangleLinesEx({-MAX_BLOCK_AREA / 2, -MAX_BLOCK_AREA / 2, MAX_BLOCK_AREA / 1, MAX_BLOCK_AREA / 1}, 3.f, bouncing_color);

            RLRectangle edit_sel = _fRectAbsSize(editor->edit_selection);
            Color bouncing_color2 = bouncing_color;
            bouncing_color2.a = (unsigned char)((float)bouncing_color.a / 2.f);
            DrawRectangleRec(edit_sel, bouncing_color2);
            DrawRectangleLinesEx(edit_sel, 1.f, GREEN);

            EndMode2DStacked();

            char buf[16] = {};
            snprintf(buf, 16, "%d:%d", (int)actual_cam.target.x, (int)actual_cam.target.y);

            _fTextDraw(&__state.text_manager, buf, {4, 4}, GREEN, 1);
        }

        float v = GetMouseWheelMove();
        _fEditorSwipeCurrentObjects(editor, v);
    }

    // printf("c\n");

    if (editor->should_display_sidebar) {
        int blackbox_startx = sidebar_left;
        int blackbox_starty = 0;
        int space = __state.framebuffer.texture.width - blackbox_startx;

        int current_position_y = blackbox_starty;

        DrawRectangle(__state.framebuffer.texture.width - space, 0, space, __state.framebuffer.texture.height, Color{0, 0, 0, 100});

        IVector2 sel_block_len = _fTextMeasure(&__state.text_manager, "sel block");
        IVector2 none_len = _fTextMeasure(&__state.text_manager, "none");

        int center = (space - sel_block_len.x) / 2;
        _fTextDraw(&__state.text_manager, "sel block", {blackbox_startx + center, current_position_y + 4}, GREEN, 1);
        current_position_y += 4 + sel_block_len.y;

        if (!selected_object.has_value()) {
            center = (space - none_len.x) / 2;

            _fTextDraw(&__state.text_manager, "none", {blackbox_startx + center, current_position_y + 4}, RED, 1);
            current_position_y += 5 + none_len.y;
        } else {
            fblock obj = selected_object.value();

            center = (space - editor->level->tilemap->tile_size.x) / 2;

            _fTilemapDraw(editor->level->tilemap, {center + blackbox_startx, current_position_y + 2}, {obj.base.tile_x, obj.base.tile_y}, 0, 0, WHITE);
            current_position_y += 2 + __state.tilemap->tile_size.y;
        }



        Color grad_black = {130, 130, 130, 0};
        Color grad_gray = GRAY;

        DrawRectangleGradientH(blackbox_startx, current_position_y + 2, space / 2, 1, grad_black, grad_gray);
        DrawRectangleGradientH(blackbox_startx + (space / 2), current_position_y + 2, space / 2, 1, grad_gray, grad_black);
        current_position_y += 4;

        center = (space - sel_block_len.x) / 2;
        _fTextDraw(&__state.text_manager, "set block", {blackbox_startx + center, current_position_y + 3}, YELLOW, 1);
        current_position_y += 6 + sel_block_len.y;

        fblock block = _fBlockFromId(editor->current_block_id);

        _fTilemapDraw(editor->level->tilemap, {blackbox_startx + 4, current_position_y + 1}, {block.base.tile_x, block.base.tile_y}, 0, 0, WHITE);
        char buf[8] = {};
        snprintf(buf, 8, "%d", (int)editor->current_block_id);

        _fTextDraw(&__state.text_manager, buf, {blackbox_startx + 15, blackbox_starty + 38}, GRAY, 1);
        // _fTextDraw(&__state.text_manager, block.name, {blackbox_startx + 28, blackbox_starty + 38}, LIGHTGRAY, 1);
        _fTextInstanceDraw(editor->object_name_label, {blackbox_startx + 28.f, blackbox_starty + 38.f});

        DrawRectangleGradientH(blackbox_startx, blackbox_starty + 46, space / 2, 1, grad_black, grad_gray);
        DrawRectangleGradientH(blackbox_startx + (space / 2), blackbox_starty + 46, space / 2, 1, grad_gray, grad_black);

        RLRectangle layer_label = {(float)blackbox_startx, (float)blackbox_starty + 47, (float)space, 8};
        char layer_text[24];
        if (CheckCollisionPointRec(mouse_pos, layer_label)) {
            snprintf(layer_text, sizeof(layer_text), "objects %d", editor->level->objects_rendered);
        } else if (editor->current_layer < 0) {
            snprintf(layer_text, sizeof(layer_text), "layer all");
        } else {
            snprintf(layer_text, sizeof(layer_text), "layer %d", editor->current_layer);
        }
        center = (space - _fTextMeasure(&__state.text_manager, layer_text).x) / 2;
        _fTextDraw(&__state.text_manager, layer_text, {blackbox_startx + center, blackbox_starty + 49}, RED, 1);

        if (!editor->should_display_selector) {
            const int previous_x = blackbox_startx + 4;
            const int next_x = blackbox_startx + space - _fButtonMeasureSizeSimple(">") - 4;
            if (_fButtonDrawSimple("<", {previous_x, blackbox_starty + 55}, WHITE, nullptr)) {
                change_layer(editor, -1);
            }
            if (_fButtonDrawSimple(">", {next_x, blackbox_starty + 55}, WHITE, nullptr)) {
                change_layer(editor, 1);
            }
        }

        DrawRectangleGradientH(blackbox_startx, blackbox_starty + 64, space / 2, 1, grad_black, grad_gray);
        DrawRectangleGradientH(blackbox_startx + (space / 2), blackbox_starty + 64, space / 2, 1, grad_gray, grad_black);

        switch (editor->button_page) {
            case 0: {
                struct fbutton btnBlock = {};
                btnBlock.text = "Blocks";

                btnBlock.position.x = blackbox_startx + ((space - _fButtonMeasureSize(&btnBlock)) / 2);
                btnBlock.position.y = blackbox_starty + 66;
                btnBlock.tint = WHITE;
                btnBlock.tr_alt_id = "editor.blocks";
                if(_fButtonDraw(&btnBlock) || IsKeyPressed(KEY_F2)) {
                    editor->should_display_selector = ~editor->should_display_selector;
                }



                if (_fEditorContainsId(editor, BLOCK_START)) {
                    struct fbutton btn = {};
                    btn.text = "Play";

                    btn.position.x = blackbox_startx + ((space - _fButtonMeasureSize(&btn)) / 2);
                    btn.position.y = blackbox_starty + 75;
                    btn.tint = WHITE;
                    btn.tr_alt_id = "editor.play";

                    if (_fButtonDraw(&btn) || IsKeyPressed(KEY_F1)) {
                        IVector2 pos = _fEditorGetPosOfFirstId(editor, BLOCK_START);

                        _fLevelLightSourceClear(editor->level);
                        _fLevelLightSourceLoad(editor->level);

                        editor->should_display_sidebar = false;
                        editor->should_process_interactions = false;
                        editor->should_playback = true;

                        free(editor->level->hitboxes);
                        editor->level->hitboxes = _fLevelGetHitboxes(editor->level);
                        editor->level->pause_world = 0;

                        felplayer* player = (felplayer*)MemAlloc(sizeof(felplayer));

                        player->base.level = editor->level;

                        _flPlayerInit(player);
                        _fEntitySetPosition(&player->base, { pos.x * player->base.hitbox.hitbox.width, pos.y * player->base.hitbox.hitbox.height });
                        _fEntityAddAccessory(&player->base, ENTITY_ACC_HAT_2);
                        _fEntityAddAccessory(&player->base, ENTITY_ACC_GLASSES_1);

                        editor->entities.push_back((fentity *)player);

#ifndef TARGET_ANDROID
                        Vector2 wanted_resolution = {
                            .x = 800 / (float)UI_SCALE,
                            .y = 600 / (float)UI_SCALE
                        };

                        // SetWindowSize(__state.base_game_size.x - __state.editor_size.x, __state.base_game_size.y - __state.editor_size.y);
                        UnloadRenderTexture(__state.framebuffer);
                        UnloadRenderTexture(__state.overlay_framebuffer);

                        __state.framebuffer = LoadRenderTexture(wanted_resolution.x, wanted_resolution.y);
                        __state.overlay_framebuffer = LoadRenderTexture(wanted_resolution.x * UI_SCALE, wanted_resolution.y * UI_SCALE);
#endif

                        editor->level->entities = RSBCreateArrayFromList_fentity(editor->entities.data(), editor->entities.size());

                        editor->f1_lock = true;

                        _fLevelLoadProcessor(editor->level);

                        _fSchedulePostDrawFunc([=](Vector2){
                            DrawRectangle(0, 0, GetRenderWidth(), GetRenderWidth(), BLACK);
                        });
                    }
                }

                if (_fButtonDrawSimple("Save", (IVector2) { blackbox_startx + ((space - _fButtonMeasureSizeSimple("Save")) / 2), blackbox_starty + 84 }, WHITE, "editor.save")) {
                    _fEditorRequestSave(editor);
                }

                Color cc = (editor->in_edit_mode) ? GREEN : RED;
                if (_fButtonDrawSimple("Edit", (IVector2) { blackbox_startx + ((space - _fButtonMeasureSizeSimple("Edit")) / 2), blackbox_starty + 93 }, cc, "editor.edit")) {
                    editor->in_edit_mode = !editor->in_edit_mode;
                }

                cc = (editor->swipe_enabled) ? GREEN : RED;
                if (_fButtonDrawSimple("Swipe", (IVector2) { blackbox_startx + ((space - _fButtonMeasureSizeSimple("Swipe")) / 2), blackbox_starty + 102 }, cc, "editor.swipe")) {
                    editor->swipe_enabled = !editor->swipe_enabled;
                }

                if (_fButtonDrawSimple("More", (IVector2) { blackbox_startx + ((space - _fButtonMeasureSizeSimple("More")) / 2), blackbox_starty + 111 }, WHITE, "editor.more")) {
                    if ((editor->button_page + 1) < MAX_BUTTON_PAGES) {
                        editor->button_page++;
                    }
                }

                break;
            }
            case 1: {
                if (_fButtonDrawSimple("Perlin Gen", (IVector2) { blackbox_startx + ((space - _fButtonMeasureSizeSimple("Perlin Gen")) / 2), blackbox_starty + 66 }, WHITE, "editor.perlin_gen")) {
                    editor->perlin = siv::PerlinNoise(editor->current_layer);

                    constexpr int chunks = 8;
                    constexpr int chunk_width = 16;
                    constexpr int chunk_height = 64;

                    int genoffset = (int)editor->level->camera.target.x / editor->level->tilemap->tile_size.x;
                    IVector2 basegenpos = {genoffset, (int)editor->level->camera.target.y / editor->level->tilemap->tile_size.y};
                    for (int ci = 0; ci < chunks; ci++) {
                        TraceLog(LOG_INFO, "Processing chunk %d", ci);
                        for (int cx = 0; cx < chunk_width; cx++) {
                            int grassLevel = chunk_height - (chunk_height * 0.5f) * editor->perlin.noise2D_01(fabs(INT_MAX / 2 + ci * chunk_width + (cx + genoffset)) * 0.01f, 0);
                            int stoneLevel = grassLevel + 4 + rand() % 3;

                            for (int cy = 0u; cy < chunk_height; cy++) {
                                if (cy == chunk_height - 1) {
                                    _fEditorPlaceBlock(editor, 118, {basegenpos.x + cx, cy - (int)((float)chunk_height / 1.5f)});
                                    continue;
                                }

                                if (cy == grassLevel) {
                                    _fEditorPlaceBlock(editor, 2, {basegenpos.x + cx, cy - (int)((float)chunk_height / 1.5f)});
                                    continue;
                                }

                                if (cy > grassLevel && cy < stoneLevel) {
                                    _fEditorPlaceBlock(editor, 19, {basegenpos.x + cx, cy - (int)((float)chunk_height / 1.5f)});
                                    continue;
                                }

                                if (cy >= stoneLevel) {
                                    _fEditorPlaceBlock(editor, 40, {basegenpos.x + cx, cy - (int)((float)chunk_height / 1.5f)});
                                    continue;
                                }
                            }
                        }

                        basegenpos.x += chunk_width;
                    }
                }

                if (_fButtonDrawSimple("Back", (IVector2) { blackbox_startx + ((space - _fButtonMeasureSizeSimple("Back")) / 2), blackbox_starty + 75 }, WHITE, "editor.back")) {
                    editor->button_page--;
                }
            }
        }
    }

    if (editor->should_playback) {
        bool flag = false;

        if (__state.ui_mode == PU_PC) {
            if (_fTranslationGetCurrentLanguage() == FLI_EnUs) {
                _fTextDraw(&__state.text_manager, "F1 to exit", {2, 2}, BLUE, 1);
            } else {
                _fTranslationQueueTextDraw({2, 2}, "editor.play.f1", 0.5, BLUE, 1);
            }
        } else {
            flag = _fButtonDrawSimple("Exit", (IVector2){4, 4}, WHITE, "editor.play.exit");
        }

        if ((IsKeyPressed(KEY_F1) && !editor->f1_lock) || flag) {
            _fLevelUnloadProcessor(editor->level);

            editor->should_display_sidebar = true;
            editor->should_process_interactions = true;
            editor->should_playback = false;
            editor->level->in_gameover_mode = 0;

#ifndef TARGET_ANDROID
            UnloadRenderTexture(__state.framebuffer);
            UnloadRenderTexture(__state.overlay_framebuffer);

            int pix = 255 / (5.f / (float)UI_SCALE);

            __state.framebuffer = LoadRenderTexture((800 + pix ) / UI_SCALE, 600 / UI_SCALE);
            __state.overlay_framebuffer = LoadRenderTexture(800 + pix, 600);
#endif

            if (editor->level->entities != NULL) {
                RSB_WRLOCK_BEGIN(editor->level->entities);
                for (unsigned int i = 0; i < editor->level->entities->len; i++) {
                    fentity* e = RSBGetAtIndex_fentity(editor->level->entities, i);
                    if (!e) continue;

                    e->cleanup(e);
                    MemFree(e);
                }
                RSB_WRLOCK_END(editor->level->entities);

                RSBDestroy_fentity(editor->level->entities);
                editor->level->entities = NULL;
            }

            editor->level->entities = 0;
            editor->entities.clear();

            const float old_vol = __state.config.volume_slider.progress;
            _fAudioFxSlideVolume(&__state.sound_engine, old_vol, 0.5f);

            _fGfxStopDamageOverlay();

            _fSchedulePostDrawFunc([=](Vector2){
                DrawRectangle(0, 0, GetRenderWidth(), GetRenderWidth(), BLACK);
            });
        }

        editor->f1_lock = false;
    }

    if (editor->should_display_selector) {
        IVector2 wsz = {
            __state.framebuffer.texture.width,
            __state.framebuffer.texture.height
        };

        Color c = BLACK;
        c.a = 128;

        DrawRectangle(0, 0, wsz.x, wsz.y, c);
    }

    if (IsKeyDown(KEY_MINUS)) {
        editor->test_z -= GetFrameTime() * 2.f;
        TraceLog(LOG_INFO, "test_z=%f", editor->test_z);
    }
    else if (IsKeyDown(KEY_EQUAL)) {
        editor->test_z += GetFrameTime() * 2.f;
        TraceLog(LOG_INFO, "test_z=%f", editor->test_z);
    }

    if (!editor->should_playback) {
        _fButtonDrawSimple("Pause", {pause_x, 4}, WHITE, "editor.pause");
    }

    if (editor->should_display_selector) {
        _fScheduleOverlayFunc([editor, bouncing_color](Vector2 mpos) {
            constexpr float offset_x = 50;
            constexpr float offset_y = 50;

            RLRectangle BG = { offset_x, offset_y, __state.overlay_framebuffer.texture.width - (offset_x * 2), __state.overlay_framebuffer.texture.height - (offset_y * 2) };
            RLRectangle blocks_check = { 0 };
            RLRectangle back = {60, 60, 50, 50};

            int blocks_count = 0;
            int layer = 1;
            int x_pos = 0;

            int mouse_button_down = 0;

            IVector2 cur_blocks_pos = { 0, 115 };
            IVector2 btn_tile_offset = {29, 6};

            constexpr float label_scaling = 5;
            float center_x = (BG.width - (editor->select_block_label.width * label_scaling)) / 2;

            DrawRectangle(BG.x, BG.y, BG.width, BG.height, { 50, 50, 50, 200 });
            DrawTextureEx(editor->select_block_label, { center_x + BG.x, BG.y + 15.f }, 0, label_scaling, WHITE);
            DrawRectangle(mpos.x, mpos.y, 10, 10, MAROON);
            if(CheckCollisionPointRec(mpos, back)) {
                btn_tile_offset.x = 31;
                if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
                    btn_tile_offset.x = 33;
                    mouse_button_down = 5;
                }
                if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
                    editor->should_display_selector = ~editor->should_display_selector;
                }
            }
            _fTilemapDrawMegatileScaled(editor->level->tilemap, {(int)back.x - 15, (int)back.y - 15}, btn_tile_offset, {2, 2}, 0, 0, WHITE, 5);
            _fTilemapDrawScaled(editor->level->tilemap, {(int)back.x + 5, (int)back.y + 5 - mouse_button_down}, {28, 6}, 0, 0, WHITE, 5);
            for (int i = 0; i < editor->block_listing->total; i++) {
                int real_id = editor->block_listing->order[i];
                fblock block = editor->block_listing->blocks[real_id];
                if (editor->block_listing->meta[real_id].parent_id == 0) {
                    if (blocks_count > 0) {
                        cur_blocks_pos.x += 100;
                    }
                    blocks_count++;

                    if (cur_blocks_pos.x >= BG.width) {
                        cur_blocks_pos.y += 60;
                        cur_blocks_pos.x = 100;
                    }
                    blocks_check = { (float)cur_blocks_pos.x,(float)cur_blocks_pos.y,(float)editor->level->tilemap->tile_size.x * 5, (float)editor->level->tilemap->tile_size.x * 5 };

                    _fTilemapDrawScaled(editor->level->tilemap, cur_blocks_pos, { block.base.tile_x, block.base.tile_y }, 0, 0, WHITE, 5);
                    if (CheckCollisionPointRec(mpos, blocks_check)) {
                        DrawRectangleRec(blocks_check, bouncing_color);
                        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                            editor->current_block_id = i;
                            editor->should_display_selector = ~editor->should_display_selector;
                        }
                    }
                }
            }

            _fSliderDraw(&editor->test_slider);
        });
    }

    // Color ccc = BLACK;
    // ccc.a = 64;
    // _fRectDraw((RLRectangle) { 32, 32, 50, 16 }, YELLOW, ORANGE, ccc);
    // _fLevelDrawPixelated(&editor->level, (IRectangle) { 32 + 1, 32 + 1, 50 - 1, 16 - 1 });
}

unsigned short _fEditorOrderToBlockId(struct feditor *editor, unsigned short id) {
    if (!editor) return INVALID_BLOCK_ID;
    if (id >= editor->block_listing->total) return INVALID_BLOCK_ID;

    return editor->block_listing->order[id];
}
unsigned short _fEditorBlockIdToOrder(struct feditor *editor, unsigned short id) {
    return _fEditorOrderToBlockId(editor, id);
}

unsigned short feditor::oib(unsigned short id) {
    return _fEditorOrderToBlockId(this, id);
}
unsigned short feditor::bio(unsigned short id) {
    return _fEditorBlockIdToOrder(this, id);
}
