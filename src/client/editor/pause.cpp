#include <fightable/button.h>
#include <fightable/editor.h>
#include <fightable/editor.hpp>
#include <fightable/notif_mgr.h>
#include <fightable/renderer.h>
#include <fightable/state.h>
#include <fightable/storage.h>
#include <fightable/translation.h>

#include <filesystem>

bool _fEditorSaveLevel(feditor *editor, const std::string &path) {
    // The render list can contain just the selected layer and may lag behind edits.
    std::vector<fblock> blocks;
    for (const auto &layer : editor->objects) {
        for (const auto &[x, column] : layer) {
            for (const auto &[y, block] : column) {
                blocks.push_back(block);
                blocks.back().base.block_x = x;
                blocks.back().base.block_y = y;
            }
        }
    }
    flevel snapshot = *editor->level;
    snapshot.objects = blocks.data();
    snapshot.data_size = blocks.size();

    const std::string temporary = path + ".fightable-tmp";
    std::error_code error;
    if (_fLevelSave(&snapshot, temporary.c_str())) {
        std::filesystem::rename(temporary, path, error);
        if (!error) {
            editor->save_path = path;
            std::string message = _fTranslationGetString("notification.editor.saved");
            message += std::filesystem::path(path).filename().string();
            _fNotifMgrSend(message.c_str());
            return true;
        }
    }
    std::filesystem::remove(temporary, error);
    _fNotifMgrSend(_fTranslationGetString("notification.editor.save_failed"));
    return false;
}

void _fEditorRequestSave(feditor *editor) {
    if (!editor->save_path.empty()) {
        _fEditorSaveLevel(editor, editor->save_path);
        return;
    }

    const int center_x = __state.framebuffer.texture.width / 2;
    const int center_y = __state.framebuffer.texture.height / 2;
    editor->filename_input = _fTextInputCreate(48, "/\\:*?\"<>|\n\r", __state.ubuntu_mono64,
                                               UI_SCALE * 7.f, 1.f, 96,
                                               {(float)center_x - 48, (float)center_y - 8});
    if (!editor->filename_input) {
        _fNotifMgrSend(_fTranslationGetString("notification.editor.save_failed"));
        return;
    }

    editor->paused = true;
    editor->save_error = nullptr;
    editor->filename_input->selected = true;
#ifdef TARGET_ANDROID
    editor->filename_input->android_editing = _fTextInputAndroidOpen(editor->filename_input);
#endif
}

void _fEditorCloseFilenameInput(feditor *editor) {
    _fTextInputDestroy(editor->filename_input);
    editor->filename_input = nullptr;
    editor->save_error = nullptr;
}

bool _fEditorDrawPauseButton(const char *text, int center, int y, const char *translation) {
    return _fButtonDrawSimple(text, {center - _fButtonMeasureSizeSimple(text) / 2, y},
                              WHITE, translation);
}

void _fEditorSchedulePauseLabel(const char *translation, int x, int y, Color color) {
    _fScheduleOverlayFunc([translation, x, y, color](Vector2) {
        const char *text = _fTranslationGetString(translation);
        float size = UI_SCALE * 7.f;
        float width = MeasureTextEx(__state.ubuntu_mono64, text, size, 1.f).x;
        RlDrawTextEx(__state.ubuntu_mono64, text, {x * (float)UI_SCALE - width / 2, y * (float)UI_SCALE},
                     size, 1.f, color);
    });
}

void _fEditorDrawPause(feditor *editor) {
    const int x = __state.framebuffer.texture.width / 2;
    const int y = __state.framebuffer.texture.height / 2;
    const bool back = IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACK);
    ClearBackground((Color){18, 22, 35, 255});
    DrawRectangle(x - 56, y - 34, 112, 68, (Color){31, 40, 58, 255});
    DrawRectangleLines(x - 56, y - 34, 112, 68, SKYBLUE);

    if (editor->filename_input) {
        _fEditorSchedulePauseLabel("editor.filename", x, y - 25, WHITE);
        _fTextInputUpdate(editor->filename_input);
#ifdef TARGET_ANDROID
        // The native keyboard owns input until the dialog hands control back.
        if (editor->filename_input->android_editing) {
            _fTextInputRenderText(editor->filename_input);
            return;
        }
#endif
        if (_fEditorDrawPauseButton("Back", x + 25, y + 15, "editor.back") || back) {
            _fEditorCloseFilenameInput(editor);
            return;
        }
        if (_fEditorDrawPauseButton("Save", x - 25, y + 15, "editor.save") || IsKeyPressed(KEY_ENTER)) {
            std::string name(editor->filename_input->buffer);
            const auto first = name.find_first_not_of(' ');
            if (first == std::string::npos) {
                editor->save_error = "editor.filename_required";
            } else {
                name = name.substr(first, name.find_last_not_of(' ') - first + 1);
                if (name.size() < 4 || name.compare(name.size() - 4, 4, ".bin") != 0) name += ".bin";
                const char *directory = _fStorageGetWritable();
                if (directory) {
                    std::string path = std::string(directory) + "/" + name;
                    if (FileExists(path.c_str()) || DirectoryExists(path.c_str())) {
                        editor->save_error = "editor.filename_exists";
                    } else if (_fEditorSaveLevel(editor, path)) {
                        _fEditorCloseFilenameInput(editor);
                        return;
                    }
                }
            }
        }
        if (editor->save_error) _fEditorSchedulePauseLabel(editor->save_error, x, y + 4, YELLOW);
        _fTextInputRenderText(editor->filename_input);
        return;
    }

    _fEditorSchedulePauseLabel("editor.paused", x, y - 25, WHITE);
    if (_fEditorDrawPauseButton("Save", x, y - 10, "editor.save")) {
        _fEditorRequestSave(editor);
    } else if (_fEditorDrawPauseButton("Back", x, y + 3, "editor.back") || back) {
        editor->paused = false;
    } else if (_fEditorDrawPauseButton("Exit", x, y + 16, "editor.play.exit")) {
        _fEditorRequestExit(editor);
    }
}
