
//          Sergei Baigerov 2024 - 2025.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <fraylib.h>
#include <fightable/storage.h>
#include <fightable/filesystem.h>
#include <fightable/loader.h>
#include <stdlib.h>

bool _fLoaderMainPrepareStorage(void) {
    TraceLog(LOG_INFO, "[LOADER] Preparing writable storage directory");

#ifdef TARGET_ANDROID
    const char *writable = _fStorageGetWritable();
    if (!writable || !ChangeDirectory(writable)) {
        TraceLog(LOG_ERROR, "[ANDROID] Cannot open app-private storage");
        return false;
    }
    return _fLoaderMainLoadAssets();
#else
    _fStoragePrepareWritable();
    char *new_assets = _fStorageAppend("assets");
    TraceLog(LOG_INFO, "[LOADER] Copying game assets (assets to %s)", new_assets);
    _fFsDirectoryCopy("assets", new_assets);
    ChangeDirectory(_fStorageGetWritable());
    free(new_assets);
    return true;
#endif
}
