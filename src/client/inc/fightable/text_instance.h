
//          Sergei Baigerov 2024 - 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <fightable/text.h>
#include <rsb/rsb_array_gen.h>

enum ftext_instance_command {
    TC_NONE = 0,
    TC_UNKNOWN,
    TC_COLOR_BASIC_TINT,
    TC_COLOR_GRADIENT
};

struct ftext_instance_entry;

enum ftext_instance_backend {
    TIB_RAYLIB = 0,
    TIB_FIGHTABLE
};

struct ftext_instance;

struct ftext_instance *_fTextInstanceCreateWithFont(const char *text, RLFont font, float size, float spacing);
struct ftext_instance *_fTextInstanceCreateWithTextMan(const char *text, struct ftext_manager *man);

void _fTextInstanceDestroy(struct ftext_instance *instance);
void _fTextInstanceDraw(struct ftext_instance *instance, Vector2 position);
Vector2 _fTextInstanceGetSize(struct ftext_instance *instance);
float _fTextInstanceGetMaxWidth(struct ftext_instance *instance);
const char *_fTextInstanceGetText(struct ftext_instance *instance);
void _fTextInstanceSetMaxWidth(struct ftext_instance *instance, float width);
void _fTextInstanceCreateController(struct ftext_instance *instance);

#ifdef __cplusplus
}
#endif
