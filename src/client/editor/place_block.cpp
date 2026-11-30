#include "fightable/block_library.h"
#include "fightable/level.h"
#include <fightable/editor.h>
#include <fightable/editor.hpp>
#include <fightable/block.h>
#include <fightable/nbt_tools.h>
#include <cstdlib>

void _fEditorPlaceBlock(struct feditor *editor, unsigned short id, IVector2 pos) {
    if (!editor || editor->in_edit_mode) return;

    editor->render_objects_dirty = true;
    auto block = _fBlockFromId(id);
    auto bmeta = editor->block_listing->meta[id];

    int layer_id = editor->current_layer;
    if (layer_id < 0) layer_id = 0;

    if (block.bits.singular && _fEditorContainsId(editor, id)) {
        IVector2 pos = _fEditorGetPosOfFirstId(editor, id);
        auto air = _fBlockFromId(0);
        air.layer_id = layer_id;

        editor->objects[layer_id][pos.x][pos.y] = air;
    } else if (bmeta.is_metaobject) {
        std::vector<unsigned short> variants = {id};

        for (int i = 0; i < editor->block_listing->total; i++) {
            fblock b = editor->block_listing->blocks[i];
            auto m = editor->block_listing->meta[i];
            if (m.parent_id == id && !m.is_metaobject) {
                variants.push_back(i);
            }
        }

        int idx = GetRandomValue(0, variants.size() - 1);
        int _id = variants[idx];

        auto b = _fBlockFromId(_id);
        b.layer_id = layer_id;

        struct flevel_registry_entry entry = { 0 };
        entry.id = ++editor->level->last_entry_id;
        entry.entry = nbt_new_tag_compound();
        entry.valid = entry.id == editor->level->last_entry_id && entry.entry != NULL && entry.id != 0;

        auto *stored = static_cast<flevel_registry_entry *>(std::malloc(sizeof(entry)));
        if (!stored) { nbt_free_tag(entry.entry); return; }
        *stored = entry;
        RSBAddElement_lre(editor->level->block_entries, stored);
        b.registry_id = entry.id;
        b.linked_reg = stored;
        editor->objects[layer_id][pos.x][pos.y] = b;

        _fLevelLightSourceClear(editor->level);
        _fLevelLightSourceLoad(editor->level);

        TraceLog(LOG_INFO, "(1) Block ID: %d", entry.id);

        return;
    }

    block.layer_id = layer_id;

    struct flevel_registry_entry entry = { 0 };
    entry.id = ++editor->level->last_entry_id;

    if (id == BLOCK_TMOVE) {
        entry.entry = nbt_new_tag_compound();
        nbt_tag_t *tag_tox = nbt_new_tag_short(4);
        nbt_tag_t *tag_toy = nbt_new_tag_short(8);

        nbt_set_tag_name_easy(tag_tox, "tmp_offset_x");
        nbt_set_tag_name_easy(tag_toy, "tmp_offset_y");

        nbt_tag_compound_append(entry.entry, tag_tox);
        nbt_tag_compound_append(entry.entry, tag_toy);
    } else {
        entry.entry = nbt_new_tag_compound();
    }
    entry.valid = entry.id == editor->level->last_entry_id && entry.entry != NULL && entry.id != 0;

    auto *stored = static_cast<flevel_registry_entry *>(std::malloc(sizeof(entry)));
    if (!stored) { nbt_free_tag(entry.entry); return; }
    *stored = entry;
    RSBAddElement_lre(editor->level->block_entries, stored);
    block.registry_id = entry.id;
    block.linked_reg = stored;
    editor->objects[layer_id][pos.x][pos.y] = block;

    _fLevelLightSourceClear(editor->level);
    _fLevelLightSourceLoad(editor->level);

    TraceLog(LOG_INFO, "(2) Block ID: %d", entry.id);
}
