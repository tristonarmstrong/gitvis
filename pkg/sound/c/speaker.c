// A small mixer on one thread. It loads ALSA at run time, so the build needs no audio headers,
// and a computer without ALSA is only silent. The device closes after 2 seconds without sound.
#define _GNU_SOURCE
#include <dlfcn.h>
#include <math.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

enum { RATE = 48000, BLOCK = 480, VOICES = 12, IDLE_BLOCKS = 200 };

typedef struct { float *data; size_t len, at; } voice;

static voice voices[VOICES];
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t wake = PTHREAD_COND_INITIALIZER;
static bool running;
static _Atomic uint64_t played;

static int (*pcm_open)(void **, const char *, int, int);
static int (*pcm_set)(void *, int, int, unsigned, unsigned, int, unsigned);
static long (*pcm_write)(void *, const void *, unsigned long);
static int (*pcm_recover)(void *, int, int);
static int (*pcm_close)(void *);

static bool load(void) {
    void *lib = dlopen("libasound.so.2", RTLD_NOW | RTLD_LOCAL);
    if (!lib) return false;
    pcm_open = (typeof(pcm_open))dlsym(lib, "snd_pcm_open");
    pcm_set = (typeof(pcm_set))dlsym(lib, "snd_pcm_set_params");
    pcm_write = (typeof(pcm_write))dlsym(lib, "snd_pcm_writei");
    pcm_recover = (typeof(pcm_recover))dlsym(lib, "snd_pcm_recover");
    pcm_close = (typeof(pcm_close))dlsym(lib, "snd_pcm_close");
    return pcm_open && pcm_set && pcm_write && pcm_recover && pcm_close;
}

// The caller holds the lock.
static bool any(void) {
    for (int i = 0; i < VOICES; i++) if (voices[i].data) return true;
    return false;
}

static void drop_all(void) {
    for (int i = 0; i < VOICES; i++) { free(voices[i].data); voices[i] = (voice){0}; }
}

static void mix(float *out) {
    memset(out, 0, BLOCK * 2 * sizeof *out);
    for (int v = 0; v < VOICES; v++) {
        voice *one = &voices[v];
        if (!one->data) continue;
        size_t n = one->len - one->at;
        if (n > BLOCK * 2) n = BLOCK * 2;
        for (size_t i = 0; i < n; i++) out[i] += one->data[one->at + i];
        one->at += n;
        if (one->at >= one->len) { free(one->data); *one = (voice){0}; }
    }
    // Soft limit, so that many sounds together do not clip.
    for (int i = 0; i < BLOCK * 2; i++) out[i] = tanhf(out[i]);
}

static void *work(void *unused) {
    (void)unused;
    float out[BLOCK * 2];
    for (;;) {
        pthread_mutex_lock(&lock);
        while (!any()) pthread_cond_wait(&wake, &lock);
        pthread_mutex_unlock(&lock);
        void *pcm = nullptr;
        // 0: playback. 14: 32-bit float. 3: interleaved. 40 ms of latency.
        bool ok = pcm_open(&pcm, "default", 0, 0) >= 0;
        if (ok && pcm_set(pcm, 14, 3, 2, RATE, 1, 40000) < 0) { pcm_close(pcm); ok = false; }
        if (!ok) {
            pthread_mutex_lock(&lock);
            drop_all();
            pthread_mutex_unlock(&lock);
            continue;
        }
        for (int idle = 0; idle < IDLE_BLOCKS;) {
            pthread_mutex_lock(&lock);
            idle = any() ? 0 : idle + 1;
            mix(out);
            pthread_mutex_unlock(&lock);
            const float *at = out;
            for (long left = BLOCK; left > 0;) {
                long n = pcm_write(pcm, at, (unsigned long)left);
                if (n < 0) n = pcm_recover(pcm, (int)n, 1);
                if (n < 0) { idle = IDLE_BLOCKS; break; }
                left -= n;
                at += n * 2;
                atomic_fetch_add(&played, (uint64_t)n);
            }
        }
        pcm_close(pcm);
    }
    return nullptr;
}

// Plays interleaved stereo samples at 48 kHz. It copies them and returns at once. -1: no sound here.
int32_t gitvis_sound_play(const float *samples, size_t len) {
    static int state; // 0: not tried, 1: ready, -1: not possible
    if (len == 0) return 0;
    pthread_mutex_lock(&lock);
    if (state == 0) state = load() ? 1 : -1;
    if (state == 1 && !running) {
        pthread_t thread;
        running = pthread_create(&thread, nullptr, work, nullptr) == 0;
        if (running) pthread_detach(thread); else state = -1;
    }
    int32_t result = -1;
    if (state == 1) {
        int slot = 0;
        // Without a free place, the sound that is nearest to its end stops.
        for (int i = 0; i < VOICES; i++) {
            if (!voices[i].data) { slot = i; break; }
            if (voices[i].len - voices[i].at < voices[slot].len - voices[slot].at) slot = i;
        }
        float *copy = malloc(len * sizeof *copy);
        if (copy) {
            memcpy(copy, samples, len * sizeof *copy);
            free(voices[slot].data);
            voices[slot] = (voice){ .data = copy, .len = len - len % 2 };
            pthread_cond_signal(&wake);
            result = 0;
        }
    }
    pthread_mutex_unlock(&lock);
    return result;
}

// The number of frames that the device took.
uint64_t gitvis_sound_frames(void) { return atomic_load(&played); }
