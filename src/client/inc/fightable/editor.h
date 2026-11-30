
//          Sergei Baigerov 2024 - 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <fightable/intvec.h>

struct feditor;

void _fEditorDraw(struct feditor *editor);
struct feditor *_fEditorCreate();
struct feditor *_fEditorCreateExt(unsigned char with_file_dialog);
void _fEditorStart(unsigned char with_file_dialog);
void _fEditorRequestExit(struct feditor *editor);
void _fEditorDestroy(struct feditor *editor);
#ifdef TARGET_ANDROID
void _fEditorFitAndroidSafeArea(struct feditor *editor);
#endif
unsigned char _fEditorContainsId(struct feditor *editor, unsigned short id);
IVector2 _fEditorGetPosOfFirstId(struct feditor *editor, unsigned short id);
IVector2 _fEditorGetPosOfFirstIdLvl(struct flevel *level, unsigned short id);
void _fEditorSwipeCurrentObjects(struct feditor *editor, float swipe_delta);
unsigned char _fEditorInPlaybackMode(struct feditor *editor);
void _fEditorPlaceBlock(struct feditor *editor, unsigned short id, IVector2 pos);
void _fEditorRequestSave(struct feditor *editor);
void _fEditorDrawPause(struct feditor *editor);

unsigned short _fEditorOrderToBlockId(struct feditor *editor, unsigned short id);
unsigned short _fEditorBlockIdToOrder(struct feditor *editor, unsigned short id);

#ifdef __cplusplus
}
#endif
