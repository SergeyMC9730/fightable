#include <fightable/editor.h>
#include <fightable/state.h>

void _fIntroMenuOnEditorCallback(void *unused) {
    _fEditorStart(1);
}

void _fIntroMenuOnEditor() {
    if (__state.menu_block_ui) return;

    _fGfxFadeOut(&__state.gfx, BLACK, 0.5);
    _fGfxSetFadeOutFunc(&__state.gfx, _fIntroMenuOnEditorCallback, 0);

    _fAudioFxSlideVolume(&__state.sound_engine, 0.f, 0.4f);

    __state.menu_block_ui = 1;
}
