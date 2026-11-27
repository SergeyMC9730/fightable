# Game client and runtime

This directory builds into `fbase`. The launcher creates the window and calls `_fInit` in [main.c](main.c), which runs the loader and supplies draw and close callbacks. [loader/draw.c](loader/draw.c) coordinates each frame and calls the [scene renderer](renderer/draw.c). This tree also contains the in-game level editor and multiplayer host.

## Subdirectories

- [anim](anim/README.md)
- [audio](audio/README.md)
- [block](block/README.md)
- [camera](camera/README.md)
- [editor](editor/README.md)
- [entity](entity/README.md)
- [etc](etc/README.md)
- [hitbox](hitbox/README.md)
- [inc](inc/README.md)
- [intro](intro/README.md)
- [level](level/README.md)
- [loader](loader/README.md)
- [mpclient](mpclient/README.md)
- [mpserver](mpserver/README.md)
- [mpshared](mpshared/README.md)
- [net](net/README.md)
- [ntldr_tui](ntldr_tui/README.md)
- [renderer](renderer/README.md)
- [singleplayer](singleplayer/README.md)
- [translation](translation/README.md)

[Back to parent guide](../README.md)
