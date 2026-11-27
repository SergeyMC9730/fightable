//          Sergei Baigerov 2024 - 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifdef TARGET_ANDROID

#include <fightable/filesystem.h>
#include <fightable/loader.h>
#include <fightable/state.h>
#include <android/asset_manager.h>
#include <android_native_app_glue.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define ASSET_MANIFEST "fightable-assets.list"
#define ASSET_STAMP "assets/.fightable-assets.list"

static unsigned char *_fLoaderAndroidReadFile(const char *path, int *size) {
    *size = 0;
    FILE *file = fopen(path, "rb");
    if (!file) return NULL;

    unsigned char *data = NULL;
    if (fseek(file, 0, SEEK_END) == 0) {
        long length = ftell(file);
        if (length >= 0 && length < INT_MAX && fseek(file, 0, SEEK_SET) == 0) {
            data = MemAlloc((unsigned int)length + 1);
            if (data && fread(data, 1, length, file) == (size_t)length) {
                data[length] = 0;
                *size = (int)length;
            } else if (data) {
                MemFree(data);
                data = NULL;
            }
        }
    }
    fclose(file);
    return data;
}

static char *_fLoaderAndroidReadText(const char *path) {
    int size;
    return (char *)_fLoaderAndroidReadFile(path, &size);
}

static bool _fLoaderAndroidWriteFile(const char *path, void *data, int size) {
    if (size < 0) return false;
    FILE *file = fopen(path, "wb");
    if (!file) return false;
    bool complete = fwrite(data, 1, size, file) == (size_t)size;
    return fclose(file) == 0 && complete;
}

static bool _fLoaderAndroidWriteText(const char *path, const char *text) {
    return _fLoaderAndroidWriteFile(path, (void *)text, strlen(text));
}

static bool _fLoaderAndroidPrepareAsset(AAssetManager *manager, const char *name, bool current) {
    char path[PATH_MAX];
    char temporary[PATH_MAX];
    if (snprintf(path, sizeof(path), "assets/%s", name) >= sizeof(path) ||
        snprintf(temporary, sizeof(temporary), "%s.tmp", path) >= sizeof(temporary)) return false;

    if (current && FileExists(path)) return true;

    char *separator = strrchr(path, '/');
    *separator = 0;
    _fFsDirectoryCreate(path);
    *separator = '/';

    AAsset *asset = AAssetManager_open(manager, name, AASSET_MODE_STREAMING);
    if (!asset) return false;

    bool complete = false;
    FILE *file = fopen(temporary, "wb");
    if (file) {
        char buffer[8192];
        int count;
        while ((count = AAsset_read(asset, buffer, sizeof(buffer))) > 0) {
            if (fwrite(buffer, 1, count, file) != (size_t)count) break;
        }
        complete = fclose(file) == 0 && count == 0 && rename(temporary, path) == 0;
        if (!complete) unlink(temporary);
    }
    AAsset_close(asset);
    return complete;
}

bool _fLoaderMainLoadAssets(void) {
    AAssetManager *manager = __state.system->activity->assetManager;
    AAsset *manifest = manager ? AAssetManager_open(manager, ASSET_MANIFEST, AASSET_MODE_BUFFER) : NULL;
    if (!manifest) {
        TraceLog(LOG_ERROR, "[ANDROID] Missing APK asset manifest: %s", ASSET_MANIFEST);
        return false;
    }

    const char *contents = AAsset_getBuffer(manifest);
    off_t size = AAsset_getLength(manifest);
    bool complete = false;
    if (contents && size > 0 && size < INT_MAX) {
        int installed_size;
        unsigned char *installed = _fLoaderAndroidReadFile(ASSET_STAMP, &installed_size);
        bool current = installed && installed_size == size && memcmp(installed, contents, size) == 0;
        if (installed) MemFree(installed);

        if (current || unlink(ASSET_STAMP) == 0 || errno == ENOENT) {
            complete = true;
            const char *line = contents;
            const char *end = contents + size;
            while (line < end) {
                const char *newline = memchr(line, '\n', end - line);
                // Each row contains a SHA-256 digest, a space, and an APK-relative path.
                if (!newline || newline - line <= 65 || line[64] != ' ' ||
                    newline - line - 65 >= PATH_MAX) {
                    TraceLog(LOG_ERROR, "[ANDROID] Invalid APK asset manifest");
                    complete = false;
                    break;
                }
                char name[PATH_MAX];
                size_t length = newline - line - 65;
                memcpy(name, line + 65, length);
                name[length] = 0;
                if (!_fLoaderAndroidPrepareAsset(manager, name, current)) {
                    TraceLog(LOG_ERROR, "[ANDROID] Failed to extract APK asset: %s", name);
                    complete = false;
                    break;
                }
                line = newline + 1;
            }
            if (complete && !current) {
                complete = _fLoaderAndroidWriteFile(ASSET_STAMP ".tmp", (void *)contents, (int)size) &&
                           rename(ASSET_STAMP ".tmp", ASSET_STAMP) == 0;
            }
        }
    }

    AAsset_close(manifest);
    if (complete) {
        SetLoadFileDataCallback(_fLoaderAndroidReadFile);
        SetLoadFileTextCallback(_fLoaderAndroidReadText);
        SetSaveFileDataCallback(_fLoaderAndroidWriteFile);
        SetSaveFileTextCallback(_fLoaderAndroidWriteText);
    } else {
        TraceLog(LOG_ERROR, "[ANDROID] Could not prepare bundled assets");
    }
    return complete;
}

#endif
