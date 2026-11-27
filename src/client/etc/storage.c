
//          Sergei Baigerov 2024 - 2025.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <fightable/storage.h>
#include <fightable/state.h>
#include <stdio.h>

#ifdef TARGET_ANDROID
#include <android_native_app_glue.h>
#endif

char fTempStorageBuffer[512] = {0};

const char *_fStorageGetWritable() {
#ifdef TARGET_ANDROID
    if (__state.system && __state.system->activity) {
        return __state.system->activity->internalDataPath;
    }
    return NULL;
#elif defined(TARGET_UNIX)
    char *home = getenv("HOME");
    if (!home) {
        return ".fightable";
    } else {
        snprintf(fTempStorageBuffer, 512, "%s/.fightable", home);
        return (const char *)fTempStorageBuffer;
    }
#else
    return ".fightable";
#endif
}

void _fStoragePrepareWritable() {
    MakeDirectory(_fStorageGetWritable());
}

#include <string.h>
#include <stdio.h>

unsigned char _fStorageFileExists(const char *file) {
    return FileExists(file);
}

char *_fStorageFind(const char *path) {
    if (!path) goto _ret;

    unsigned int len = strlen(path) + 1;
    char *buf = NULL;
    const char *storage_path = path;
    const char *pattern = "%s";

    if (_fStorageFileExists(path)) goto _begin;

    storage_path = _fStorageGetWritable();
    len += strlen(storage_path) + 1;
    pattern = "%s/%s";
_begin:
    buf = (char *)MemAlloc(len);
    snprintf(buf, len, pattern, storage_path, path);
_ret:
    return buf;
}

// free memory after use
char *_fStorageAppend(const char *path) {
    const char *storage = _fStorageGetWritable();

    size_t buf_size = strlen(storage) + 1 + strlen(path) + 1;
    char *buf = (char *)malloc(buf_size);

    snprintf(buf, buf_size, "%s/%s", storage, path);

    return buf;
}
