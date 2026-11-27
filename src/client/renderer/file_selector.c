
//          Sergei Baigerov 2024 - 2025.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <nt5emul/tui/environment.h>
#include <nt5emul/tui/rectangle.h>
#include <nt5emul/tui/frame.h>
#include <nt5emul/tui/text.h>
#include <fightable/renderer.h>
#include <fightable/state.h>

#include <math.h>

static Vector2 selector_grid(void) {
    Vector2 cell = _ntGetTuiEnvironment()->base_font_size;
    return (Vector2){
        cell.x > 0 ? (int)(__state.overlay_framebuffer.texture.width / cell.x) : 0,
        cell.y > 0 ? (int)(__state.overlay_framebuffer.texture.height / cell.y) : 0
    };
}

static int selector_page_size(Vector2 grid) {
    // Leave space for the frame, navigation entries, and footer.
    int rows = (int)grid.y - 7;
    return rows > 0 ? rows : 1;
}

static void cancel_selector(struct nt_file_selector_menu *menu) {
    menu->callback(menu, NULL);
    if (__state.current_search_menu == menu) _fCloseFileSelector();
}

void _fUpdateFileSelector(void) {
    struct nt_file_selector_menu *menu = __state.current_search_menu;
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACK)) {
        cancel_selector(menu);
        return;
    }

    Vector2 grid = selector_grid();
    if (grid.x < 8 || grid.y < 8) return;

    int page_size = selector_page_size(grid);
    if (page_size != menu->items_per_page) {
        menu->page = menu->page * menu->items_per_page / page_size;
        menu->items_per_page = page_size;
        _ntFileSelectorSetListing(menu);
    }

    if (__state.ui_mode == PU_MOBILE) {
        Vector2 cell = _ntGetTuiEnvironment()->base_font_size;
        Texture2D overlay = __state.overlay_framebuffer.texture;
        RLRectangle dest = _fGetTextureDestination(overlay);
        float scale = dest.height / overlay.height;
        Vector2 pointer = GetMousePosition();
        Vector2 position = {(pointer.x - dest.x) / scale / cell.x, (pointer.y - dest.y) / scale / cell.y};
        RLRectangle list = {3, 3, grid.x - 6, grid.y - 5};
        RLRectangle back = {grid.x - 8, grid.y - 1, 8, 1};

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            menu->touch_active = CheckCollisionPointRec(position, list) ||
                                 CheckCollisionPointRec(position, back);
            menu->touch_start = position;
            menu->touch_moved = false;
        }
        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) && menu->touch_active) {
            menu->touch_last = position;
            if (fabsf(position.y - menu->touch_start.y) >= 0.5f ||
                fabsf(position.x - menu->touch_start.x) >= 1.f) {
                menu->touch_moved = true;
            }
        }
        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT) && menu->touch_active) {
            menu->touch_active = false;
            // On Android raylib keeps the last active touch position on release.
            Vector2 end = menu->touch_last;
            Vector2 start = menu->touch_start;
            float dy = end.y - start.y;
            if (CheckCollisionPointRec(start, list) && fabsf(dy) >= 1.f &&
                fabsf(dy) * cell.y > fabsf(end.x - start.x) * cell.x) {
                if (dy < 0 && menu->has_next_page) {
                    _ntFileSelectorClick(menu->base.items_total - 1, &menu->base);
                } else if (dy > 0 && menu->page > 0) {
                    _ntFileSelectorClick(0, &menu->base);
                }
            } else if (!menu->touch_moved) {
                if (CheckCollisionPointRec(start, back) && CheckCollisionPointRec(end, back)) {
                    cancel_selector(menu);
                } else if (CheckCollisionPointRec(start, list) && CheckCollisionPointRec(end, list)) {
                    int item = (int)start.y - menu->base.y;
                    if (item == (int)end.y - menu->base.y && item >= 0 && item < menu->base.items_total) {
                        _ntFileSelectorClick(item, &menu->base);
                    }
                }
            }
            return;
        }
    }
    _ntUpdateFileSelector(menu);
}

void _fDrawFileSelector(void *unused) {
    Vector2 grid = selector_grid();
    if (grid.x < 8 || grid.y < 8) return;

    Vector2 cell = _ntGetTuiEnvironment()->base_font_size;
    Color gray = (Color){30, 30, 30, 255};
    RLRectangle frame = {2, 2, grid.x - 5, grid.y - 4};

    ClearBackground(gray);
    _ntTuiDrawFrame(frame, WHITE, NULL);
    _ntTuiDrawTextCentered("SELECT FILE", -1, 1, WHITE);
    if (__state.ui_mode == PU_MOBILE) {
        struct nt_file_selector_menu *menu = __state.current_search_menu;
        if (menu && (menu->page > 0 || menu->has_next_page)) {
            _ntTuiDrawText("Swipe to scroll", 2, grid.y - 1, YELLOW);
        }
        _ntTuiDrawRectangle((RLRectangle){grid.x - 8, grid.y - 1, 8, 1}, WHITE);
        _ntTuiDrawText("BACK", grid.x - 6, grid.y - 1, BLACK);
    } else {
        _ntTuiDrawTextCentered("Press ESC to leave", -1, grid.y - 1, YELLOW);
    }

    if (__state.current_search_menu) {
        BeginScissorMode(3 * cell.x, 3 * cell.y, (grid.x - 6) * cell.x, (grid.y - 5) * cell.y);
        _ntTuiDrawMenu(__state.current_search_menu->base);
        EndScissorMode();
    }
}

void _fFileSelectorCallback(struct nt_file_selector_menu *menu, const char *file_path) {
    if (file_path) {
        TraceLog(LOG_INFO, "User selected \"%s\"", file_path);
    } else {
        TraceLog(LOG_INFO, "User aborted file selection");
    }

    _fCloseFileSelector();
}

void _fOpenFileSelector(const char *path, void (*callback)(struct nt_file_selector_menu *menu, const char *file_path)) {
    if (__state.current_search_menu) {
        TraceLog(LOG_ERROR, "Cannot open file selector because it's already loaded");
        return;
    }

    if (!path) return;
    if (!callback) callback = _fFileSelectorCallback;

    int c = selector_page_size(selector_grid());

    __state.current_search_menu = _ntLoadFileSelector(path, c);
    __state.current_search_menu->callback = callback;
    __state.current_search_menu->base.x = 4;
    __state.current_search_menu->base.y = 3;
}

void _fCloseFileSelector() {
    if (__state.current_search_menu) {
        _ntUnloadFileSelector(__state.current_search_menu);
        __state.current_search_menu = NULL;
    }
}
