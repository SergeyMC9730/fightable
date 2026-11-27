
//          Sergei Baigerov 2024 - 2025.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#pragma once

#include "raylib.h"
#include <fraylib.h>

#ifdef __cplusplus
extern "C" {
#endif

#include <nt5emul/renderer_event.h>
#include <rsb/rsb_array_gen.h>

struct frenderer_sched {
	renderer_event_t func;
	long double delay;
	int times;
};

struct nt_file_selector_menu;

void _fDraw();

// raylib additions

// switch to the texture mode in stack mode
//
// - stack mode means that rendertextures can be pushed and pulled out of the stack
// - if there are gonna be more than R2D_STACK_SIZE textures inside this stack, this function would behave like a standard `BeginTextureMode` function
//
// made for making some routines easier in implementation
void BeginTextureModeStacked(RenderTexture2D txt);

// move from the texture mode in stack mode
//
// - stack mode means that rendertextures can be pushed and pulled out of the stack
//
// made for making some routines easier in implementation
void EndTextureModeStacked();

// switch to the camera mode in stack mode
//
// - stack mode means that cameras can be pushed and pulled out of the stack
// - if there are gonna be more than R2D_STACK_SIZE textures inside this stack, this function would behave like a standard `BeginMode2D` function
//
// made for making some routines easier in implementation
void BeginMode2DStacked(Camera2D cam);

// move from the 2d mode in stack mode
//
// - stack mode means that cameras can be pushed and pulled out of the stack
//
// made for making some routines easier in implementation
void EndMode2DStacked();

// tries to find main framebuffer inside the rendertexture stack
// if it fails, it returns -1
// else it returns index inside the stack
int _ntRendererGetMainIdxInStack();

void _fScheduleOverlayFunc(renderer_event_t on_draw);
void _fSchedulerIterateOverlays();
unsigned char _fSchedulerInOverlay();

void _fSchedulePostDrawFunc(renderer_event_t on_draw);
void _fSchedulerIteratePostDraws();
unsigned char _fSchedulerInPostDraw();

unsigned char _fSchedulerInScheduler();

// schedules a `func` to be called before draw after `delay` seconds.
// required function will be called `n` times.
// ! timer accuracity depends on framerate !
// ! for more precise stuff use _ntInstallTimer and _ntSetupTimerSync !
// void _fSchedule(renderer_event_t func, long double delay, int n);

Vector2 _fPosScreenToFramebuffer(Vector2 pos);
Vector2 _fPosScreenToOverlay(Vector2 pos);
Vector2 _fPosFramebufferToScreen(Vector2 pos);
Vector2 _fPosOverlayToScreen(Vector2 pos);
Vector2 _fPosFramebufferToOverlay(Vector2 pos);
Vector2 _fPosOverlayToFramebuffer(Vector2 pos);

RLRectangle _fRectFramebufferToOverlay(RLRectangle rect);

Vector2 _fGetMousePosPix();
Vector2 _fGetMousePosOverlay();
RLRectangle _fGetTextureDestination(Texture2D texture);

#ifdef TARGET_ANDROID
RLRectangle _fAndroidGetSafeArea(Vector2 render_size);
#endif

// check if function has been runned inside the renderer thread
unsigned char _ntRendererInThread();

// Draw a grid centered at (0, y, 0)
void DrawGridEx(int slices, float spacing, float y);

void _fOpenFileSelector(const char *path, void (*callback)(struct nt_file_selector_menu *menu, const char *file_path));
void _fCloseFileSelector();

void _fOpenOnScreenKeyboard(RLRectangle input_field, char *buffer, unsigned int buffer_size, renderer_event_t on_complete);
void _fCloseOnScreenKeyboard();
void _fDrawOnScreenKeyboard();

void _fDrawRenderTexture(RenderTexture2D rtx, Vector2 pos, Color tint, float scale, Vector2 portion_pos, Vector2 portion_sz);

void _ntRendererDrawStretchedTexture(Texture2D texture, bool x_stretched, bool y_stretched, float xstretchmul, float ysctretchmul, Vector2 pos, Vector2 origin);
void _ntRendererDrawSizedTexture(Texture2D texture, Vector2 size, Vector2 pos, Vector2 origin, bool inside_scale);

Vector2 _fGetCurrentFramebufferSize();

unsigned char _fKeyPressedR(int key);

extern unsigned int UI_SCALE;

#ifdef __cplusplus

}

#include <functional>

using foverlay_callback = std::function<void(Vector2)>;

void _fSchedulePostDrawFunc(const foverlay_callback &callback);
void _fScheduleOverlayFunc(const foverlay_callback &callback);
#endif
