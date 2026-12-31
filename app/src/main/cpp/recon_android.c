#include <android/log.h>
#include <jni.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define TAG "reconDS"

void recon_set_scale(unsigned n, int native_scale);
void recon_gl3d_enable(int on);
int recon_perf_text(char *out, unsigned size);
int recon_perf_recent(char *out, unsigned size);
int measure_text(char *out, unsigned size);
int measure_threads(char *out, unsigned size);
void recon_set_catch_up(int on);
int recon_profile_write(const char *path);
unsigned recon_page_scale(void);
void recon_drs_set(unsigned enabled, unsigned floor);
__attribute__((weak)) void recon_crash_log_fd(int fd);
__attribute__((weak)) void recon_crash_line_fd(int fd);

static int g_fd = -1;
extern unsigned recon_present_flips;

static void log_line(const char *level, const char *txt) {
    __android_log_print(level[0] == 'E' ? ANDROID_LOG_ERROR : ANDROID_LOG_INFO,
                        TAG, "%s", txt);
    time_t t = time(NULL);
    struct tm tm;
    localtime_r(&t, &tm);
    if (g_fd >= 0) {
        char line[1200];
        int n = snprintf(line, sizeof(line), "%02d:%02d:%02d %s core: %s\n", tm.tm_hour, tm.tm_min, tm.tm_sec, level, txt);
        if (n >= (int)sizeof(line)) n = (int)sizeof(line) - 1;
        if (n > 0) { ssize_t w = write(g_fd, line, (size_t)n); (void)w; }
    }
}

JNIEXPORT jint JNICALL
Java_com_seedlessds_core_SeedlessCore_presentFlips(JNIEnv *env, jclass c) {
    (void)env; (void)c;
    return (jint)recon_present_flips;
}

JNIEXPORT void JNICALL
Java_com_seedlessds_core_SeedlessCore_logFd(JNIEnv *env, jclass c, jint fd) {
    (void)env; (void)c;
    if (g_fd >= 0) close(g_fd);
    g_fd = fd >= 0 ? dup(fd) : -1;
    if (recon_crash_line_fd) recon_crash_line_fd(g_fd);
}

JNIEXPORT void JNICALL
Java_com_seedlessds_core_SeedlessCore_crashLogFd(JNIEnv *env, jclass c, jint fd) {
    (void)env; (void)c;
    if (!recon_crash_log_fd) return;
    recon_crash_log_fd(fd >= 0 ? dup(fd) : -1);
}

static void log_linef(const char *level, const char *fmt, ...) {
    char b[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(b, sizeof(b), fmt, ap);
    va_end(ap);
    log_line(level, b);
}

JNIEXPORT void JNICALL
Java_com_seedlessds_core_SeedlessCore_setInternalResolution(JNIEnv *env, jclass c, jint n, jboolean native_scale) {
    (void)env; (void)c;
    recon_set_scale((unsigned)n, native_scale ? 1 : 0);
    log_linef("I", "internal scale set to x%d (native delivery %d)", (int)n, native_scale ? 1 : 0);
}

JNIEXPORT jint JNICALL
Java_com_seedlessds_core_SeedlessCore_pageScale(JNIEnv *env, jclass c) {
    (void)env; (void)c;
    return (jint)recon_page_scale();
}

JNIEXPORT void JNICALL
Java_com_seedlessds_core_SeedlessCore_setDynamicResolution(JNIEnv *env, jclass c, jboolean enabled, jint floor) {
    (void)env; (void)c;
    recon_drs_set(enabled ? 1u : 0u, (unsigned)floor);
    log_linef("I", "dynamic 3D resolution %s (floor x%d)", enabled ? "on" : "off", (int)floor);
}

JNIEXPORT void JNICALL
Java_com_seedlessds_core_SeedlessCore_setCatchUp(JNIEnv *env, jclass c, jboolean enabled) {
    (void)env; (void)c;
    recon_set_catch_up(enabled == JNI_TRUE);
}

JNIEXPORT void JNICALL
Java_com_seedlessds_core_SeedlessCore_setGpu3d(JNIEnv *env, jclass c, jboolean enabled) {
    (void)env; (void)c;
    recon_gl3d_enable(enabled ? 1 : 0);
    log_linef("I", "3D renderer: %s", enabled ? "GPU" : "software");
}

JNIEXPORT jboolean JNICALL
Java_com_seedlessds_core_SeedlessCore_writeProfile(JNIEnv *env, jclass c, jstring path) {
    (void)c;
    const char *text = (*env)->GetStringUTFChars(env, path, NULL);
    if (!text) return JNI_FALSE;
    int ok = recon_profile_write(text);
    (*env)->ReleaseStringUTFChars(env, path, text);
    return ok ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT jstring JNICALL
Java_com_seedlessds_core_SeedlessCore_perfText(JNIEnv *env, jclass c) {
    (void)c;
    char text[768];
    recon_perf_text(text, sizeof text);
    return (*env)->NewStringUTF(env, text);
}

JNIEXPORT jstring JNICALL
Java_com_seedlessds_core_SeedlessCore_measureText(JNIEnv *env, jclass c) {
    (void)c;
    char text[2048] = "";
    int used = measure_text(text, 1024);
    if (used > 0 && used < 1024) {
        used += snprintf(text + used, sizeof text - (size_t)used, " | threads: ");
        measure_threads(text + used, (unsigned)(sizeof text - (size_t)used));
    }
    return (*env)->NewStringUTF(env, text);
}

JNIEXPORT jstring JNICALL
Java_com_seedlessds_core_SeedlessCore_perfRecent(JNIEnv *env, jclass c) {
    (void)c;
    char text[384];
    recon_perf_recent(text, sizeof text);
    return (*env)->NewStringUTF(env, text);
}

JNIEXPORT void JNICALL
Java_com_seedlessds_core_SeedlessCore_logRomEvent(JNIEnv *env, jclass c, jstring ev, jstring name) {
    (void)c;
    const char *e = ev ? (*env)->GetStringUTFChars(env, ev, NULL) : "?";
    const char *n = name ? (*env)->GetStringUTFChars(env, name, NULL) : "?";
    log_linef("I", "=== ROM %s: %s ===", e, n);
    if (ev)  (*env)->ReleaseStringUTFChars(env, ev, e);
    if (name) (*env)->ReleaseStringUTFChars(env, name, n);
}
