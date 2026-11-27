# Android platform integration

The [packaging script](../../../../android_setup.sh) generates an asset manifest with APK-relative paths and content digests. At startup [assets.c](assets.c) extracts those files into the app-private `assets/` directory using the activity's asset manager. A manifest change refreshes the files and any missing extracted file is restored on startup. Settings, saved levels, and multiplayer downloads use their existing paths outside that directory. Public raylib file callbacks let resource loaders read the same files as the game's native filesystem code.

[FightableActivity](../../../../android/FightableActivity.java) extends Android's NativeActivity and opens an EditText dialog for game fields. [text_input.c](text_input.c) hands the completed UTF-8 edit back to the game thread through JNI.

[Back to parent guide](../README.md)
