//          Sergei Baigerov 2024 - 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifdef TARGET_ANDROID

#include <fightable/state.h>
#include <fightable/text_input.h>
#include <android_native_app_glue.h>
#include <pthread.h>
#include <string.h>

// Java publishes a single completed edit. Only the game thread touches the field.
static pthread_mutex_t edit_mutex = PTHREAD_MUTEX_INITIALIZER;
static jlong next_session;
static jlong active_session;
static struct ftext_input *active_field;
static char *completed_text;
static int completed_cursor;
static bool completed;

static jbyteArray utf8_array(JNIEnv *env, const char *text) {
    jsize length = strlen(text);
    jbyteArray bytes = (*env)->NewByteArray(env, length);
    if (bytes && length) {
        (*env)->SetByteArrayRegion(env, bytes, 0, length, (const jbyte *)text);
    }
    return bytes;
}

bool _fTextInputAndroidOpen(struct ftext_input *field) {
    if (!__state.system || !__state.system->activity) return false;
    ANativeActivity *activity = __state.system->activity;
    JavaVM *vm = activity->vm;
    JNIEnv *env = NULL;
    jint status = (*vm)->GetEnv(vm, (void **)&env, JNI_VERSION_1_6);
    bool attached = status == JNI_EDETACHED;
    if (attached) status = (*vm)->AttachCurrentThread(vm, &env, NULL);
    if (status != JNI_OK) return false;

    bool opened = false;
    if ((*env)->PushLocalFrame(env, 4) == JNI_OK) {
        jclass type = (*env)->GetObjectClass(env, activity->clazz);
        jmethodID show = type ? (*env)->GetMethodID(env, type, "showTextInput", "(J[B[BII)V") : NULL;
        if (show) {
            jbyteArray text = utf8_array(env, field->buffer);
            jbyteArray restricted = NULL;
            if (!(*env)->ExceptionCheck(env)) {
                restricted = utf8_array(env, field->restricted ? field->restricted : "");
            }
            if (text && restricted && !(*env)->ExceptionCheck(env)) {
                pthread_mutex_lock(&edit_mutex);
                active_session = ++next_session;
                active_field = field;
                pthread_mutex_unlock(&edit_mutex);
                (*env)->CallVoidMethod(env, activity->clazz, show, next_session, text, restricted,
                                       (jint)field->pointer_char_index, (jint)field->max_characters);
                opened = !(*env)->ExceptionCheck(env);
                if (!opened) _fTextInputAndroidForget(field);
            }
        }
        (*env)->PopLocalFrame(env, NULL);
    }
    if ((*env)->ExceptionCheck(env)) {
        (*env)->ExceptionDescribe(env);
        (*env)->ExceptionClear(env);
    }
    if (attached) (*vm)->DetachCurrentThread(vm);
    return opened;
}

JNIEXPORT void JNICALL Java_dogotrigger_fightable_FightableActivity_finishTextInput(
    JNIEnv *env, jclass type, jlong session, jbyteArray bytes, jint cursor) {
    (void)type;
    pthread_mutex_lock(&edit_mutex);
    if (session == active_session && active_field && !completed) {
        jsize length = (*env)->GetArrayLength(env, bytes);
        completed_text = malloc((size_t)length + 1);
        if (completed_text) {
            (*env)->GetByteArrayRegion(env, bytes, 0, length, (jbyte *)completed_text);
            if ((*env)->ExceptionCheck(env)) {
                free(completed_text);
                completed_text = NULL;
            } else {
                completed_text[length] = 0;
            }
        }
        completed_cursor = cursor;
        completed = true;
    }
    pthread_mutex_unlock(&edit_mutex);
}

bool _fTextInputAndroidPoll(struct ftext_input *field, char **text, int *cursor) {
    pthread_mutex_lock(&edit_mutex);
    bool ready = active_field == field && completed;
    if (ready) {
        *text = completed_text;
        *cursor = completed_cursor;
        completed_text = NULL;
        completed = false;
        active_field = NULL;
    }
    pthread_mutex_unlock(&edit_mutex);
    return ready;
}

void _fTextInputAndroidForget(struct ftext_input *field) {
    pthread_mutex_lock(&edit_mutex);
    if (active_field == field) {
        free(completed_text);
        completed_text = NULL;
        completed = false;
        active_field = NULL;
    }
    pthread_mutex_unlock(&edit_mutex);
}

#endif
