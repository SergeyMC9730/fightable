#ifdef TARGET_ANDROID

#include <fightable/renderer.h>
#include <jni.h>
#include <pthread.h>

struct window_insets {
    int width, height;
    int left, top, right, bottom;
};

static pthread_mutex_t insets_mutex = PTHREAD_MUTEX_INITIALIZER;
static struct window_insets current_insets;

// The Activity writes window coordinates. The game reads one snapshot per frame.
JNIEXPORT void JNICALL Java_dogotrigger_fightable_FightableActivity_updateSafeArea(
    JNIEnv *env, jclass type, jint width, jint height, jint left, jint top, jint right, jint bottom) {
    (void)env;
    (void)type;
    pthread_mutex_lock(&insets_mutex);
    current_insets = (struct window_insets){width, height, left, top, right, bottom};
    pthread_mutex_unlock(&insets_mutex);
}

RLRectangle _fAndroidGetSafeArea(Vector2 render_size) {
    pthread_mutex_lock(&insets_mutex);
    struct window_insets insets = current_insets;
    pthread_mutex_unlock(&insets_mutex);

    RLRectangle full = {0, 0, render_size.x, render_size.y};
    if (insets.width <= 0 || insets.height <= 0 ||
        insets.left + insets.right >= insets.width || insets.top + insets.bottom >= insets.height) {
        return full;
    }

    float sx = render_size.x / insets.width;
    float sy = render_size.y / insets.height;
    return (RLRectangle){
        (int)(insets.left * sx + 0.5f), (int)(insets.top * sy + 0.5f),
        (int)((insets.width - insets.left - insets.right) * sx + 0.5f),
        (int)((insets.height - insets.top - insets.bottom) * sy + 0.5f)
    };
}

#endif
