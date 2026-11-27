#include <fightable/renderer.h>
#include <fightable/state.h>

Vector2 _fGetMousePosPix() {
    Vector2 mouse_pos = GetMousePosition();

    mouse_pos.x -= __state.mouse_pos_offset.x;
    mouse_pos.y -= __state.mouse_pos_offset.y;

    return _fPosScreenToFramebuffer(mouse_pos);
}
Vector2 _fGetMousePosOverlay() {
#ifdef TARGET_ANDROID
    Texture2D overlay = __state.overlay_framebuffer.texture;
    RLRectangle dest = _fGetTextureDestination(overlay);
    Vector2 pointer = GetMousePosition();
    float scale = overlay.height / dest.height;
    return (Vector2){(pointer.x - dest.x) * scale, (pointer.y - dest.y) * scale};
#else
    return _fPosFramebufferToOverlay(_fGetMousePosPix());
#endif
}
