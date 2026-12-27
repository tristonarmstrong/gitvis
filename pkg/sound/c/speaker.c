// A small mixer on one thread. The device closes after 2 seconds without sound.
// Linux: it loads ALSA at run time, so the build needs no audio headers, and a computer without ALSA is only silent.
// macOS: it plays through an Audio Queue.
#define _GNU_SOURCE
#ifdef __APPLE__
#include <AudioToolbox/AudioToolbox.h>
#include <dispatch/dispatch.h>
#else
#include <dlfcn.h>
#endif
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

// Each system has these four functions. `device_write` waits until the device takes the block.
#ifdef __APPLE__

enum { BUFFERS = 4 }; // 40 ms of latency, as on Linux.

typedef struct {
    AudioQueueRef queue;
    AudioQueueBufferRef buffers[BUFFERS];
    dispatch_semaphore_t empty;
    unsigned next;
    bool started;
} device;

static device speaker;

static bool device_load(void) { return true; }

// The queue gives the buffers back in the order in which it got them.
static void buffer_done(void *user, AudioQueueRef queue, AudioQueueBufferRef buffer) {
    (void)queue; (void)buffer;
    dispatch_semaphore_signal(((device *)user)->empty);
}

static void device_close(device *d) {
    AudioQueueDispose(d->queue, true);
    dispatch_release(d->empty);
    *d = (device){0};
}

static device *device_open(void) {
    device *d = &speaker;
    AudioStreamBasicDescription format = {
        .mSampleRate = RATE,
        .mFormatID = kAudioFormatLinearPCM,
        .mFormatFlags = kAudioFormatFlagIsFloat | kAudioFormatFlagIsPacked,
        .mBytesPerPacket = 2 * sizeof(float),
        .mFramesPerPacket = 1,
        .mBytesPerFrame = 2 * sizeof(float),
        .mChannelsPerFrame = 2,
        .mBitsPerChannel = 32,
    };
    *d = (device){0};
    if (AudioQueueNewOutput(&format, buffer_done, d, nullptr, nullptr, 0, &d->queue) != noErr) return nullptr;
    // The first value is 0, because a release below the first value stops the program.
    d->empty = dispatch_semaphore_create(0);
    for (int i = 0; i < BUFFERS; i++) {
        dispatch_semaphore_signal(d->empty);
        if (AudioQueueAllocateBuffer(d->queue, BLOCK * 2 * sizeof(float), &d->buffers[i]) != noErr) {
            device_close(d);
            return nullptr;
        }
    }
    return d;
}

static bool device_write(device *d, const float *samples) {
    // A device that stops must not hold the thread.
    if (dispatch_semaphore_wait(d->empty, dispatch_time(DISPATCH_TIME_NOW, NSEC_PER_SEC)) != 0) return false;
    AudioQueueBufferRef buffer = d->buffers[d->next % BUFFERS];
    memcpy(buffer->mAudioData, samples, BLOCK * 2 * sizeof *samples);
    buffer->mAudioDataByteSize = BLOCK * 2 * sizeof *samples;
    if (AudioQueueEnqueueBuffer(d->queue, buffer, 0, nullptr) != noErr) return false;
    d->next++;
    // The start waits for all buffers, so that the first sound has no gap.
    if (!d->started && d->next == BUFFERS) {
        if (AudioQueueStart(d->queue, nullptr) != noErr) return false;
        d->started = true;
    }
    atomic_fetch_add(&played, BLOCK);
    return true;
}

#else

typedef void device;

static int (*pcm_open)(void **, const char *, int, int);
static int (*pcm_set)(void *, int, int, unsigned, unsigned, int, unsigned);
static long (*pcm_write)(void *, const void *, unsigned long);
static int (*pcm_recover)(void *, int, int);
static int (*pcm_close)(void *);

static bool device_load(void) {
    void *lib = dlopen("libasound.so.2", RTLD_NOW | RTLD_LOCAL);
    if (!lib) return false;
    pcm_open = (typeof(pcm_open))dlsym(lib, "snd_pcm_open");
    pcm_set = (typeof(pcm_set))dlsym(lib, "snd_pcm_set_params");
    pcm_write = (typeof(pcm_write))dlsym(lib, "snd_pcm_writei");
    pcm_recover = (typeof(pcm_recover))dlsym(lib, "snd_pcm_recover");
    pcm_close = (typeof(pcm_close))dlsym(lib, "snd_pcm_close");
    return pcm_open && pcm_set && pcm_write && pcm_recover && pcm_close;
}

static void device_close(device *d) { pcm_close(d); }

static device *device_open(void) {
    void *pcm = nullptr;
    if (pcm_open(&pcm, "default", 0, 0) < 0) return nullptr;
    // 0: playback. 14: 32-bit float. 3: interleaved. 40 ms of latency.
    if (pcm_set(pcm, 14, 3, 2, RATE, 1, 40000) < 0) { pcm_close(pcm); return nullptr; }
    return pcm;
}

static bool device_write(device *d, const float *samples) {
    for (long left = BLOCK; left > 0;) {
        long n = pcm_write(d, samples, (unsigned long)left);
        if (n < 0) n = pcm_recover(d, (int)n, 1);
        if (n < 0) return false;
        left -= n;
        samples += n * 2;
        atomic_fetch_add(&played, (uint64_t)n);
    }
    return true;
}

#endif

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
        device *d = device_open();
        if (!d) {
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
            if (!device_write(d, out)) break;
        }
        device_close(d);
    }
    return nullptr;
}

// Plays interleaved stereo samples at 48 kHz. It copies them and returns at once. -1: no sound here.
int32_t gitvis_sound_play(const float *samples, size_t len) {
    static int state; // 0: not tried, 1: ready, -1: not possible
    if (len == 0) return 0;
    pthread_mutex_lock(&lock);
    if (state == 0) state = device_load() ? 1 : -1;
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
