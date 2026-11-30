
//          Sergei Baigerov 2024 - 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <fightable/editor.hpp>
#include <fightable/editor.h>
#include <fightable/state.h>

void _fEditorSwipeCurrentObjects(struct feditor *editor, float swipe_delta) {
    // TraceLog(LOG_INFO, "Swiping objects by %f", swipe_delta);

    if (swipe_delta > 0.f) {
        editor->current_order_id = (editor->current_order_id + 1) % editor->block_listing->total;
    } else if (swipe_delta < 0.f) {
        if (editor->current_order_id == 0) {
            editor->current_order_id = editor->block_listing->total - 1;
        } else {
            editor->current_order_id = (editor->current_order_id - 1) % editor->block_listing->total;
        }
    } else {
        return;
    }

    editor->current_block_id = editor->oib(editor->current_order_id);
    auto b = editor->block_listing->blocks[editor->current_block_id];
    auto m = editor->block_listing->meta[editor->current_block_id];
    if (m.parent_id != 0) {
        _fEditorSwipeCurrentObjects(editor, (swipe_delta > 0.f) ? 1.f : -1.f);
    } else {
        if (editor->object_name_label) {
            _fTextInstanceDestroy(editor->object_name_label);
        }
        editor->object_name_label = _fTextInstanceCreateWithTextMan(m.name, &__state.text_manager);
        _fTextInstanceSetMaxWidth(editor->object_name_label, _fTextMeasure(&__state.text_manager, "AAAAA").x);
    }
}
