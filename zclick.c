#include <jni.h>
#include <dlfcn.h>
#include <pthread.h>
#include <unistd.h>

typedef void (*FeedFn)(char, char, short, short, int);

#define POINTER_ID 5
#define DOWN_US 30000
#define GAP_US 70000

static FeedFn g_feed = 0;
static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
static int running = 0, alive = 0, cx = 0, cy = 0;

static int resolve(void) {
    void *h;
    if (g_feed) return 1;
    h = dlopen("libminecraftpe.so", RTLD_NOW | RTLD_NOLOAD);
    if (!h) h = dlopen("libminecraftpe.so", RTLD_NOW);
    if (!h) return 0;
    g_feed = (FeedFn)dlsym(h, "_ZN10Multitouch4feedEccssi");
    return g_feed != 0;
}

static void *loop(void *arg) {
    (void)arg;
    for (;;) {
        int x, y;
        pthread_mutex_lock(&mu);
        if (!running) {
            alive = 0;
            pthread_mutex_unlock(&mu);
            return 0;
        }
        x = cx;
        y = cy;
        pthread_mutex_unlock(&mu);
        g_feed(1, 1, (short)x, (short)y, POINTER_ID);
        usleep(DOWN_US);
        g_feed(1, 0, (short)x, (short)y, POINTER_ID);
        usleep(GAP_US);
    }
}

JNIEXPORT jint JNICALL
Java_com_vologhat_Clicker_nTouch(JNIEnv *env, jclass cls, jint down, jint x, jint y) {
    int rc = 0;
    (void)env; (void)cls;
    if (!resolve()) return 1;
    pthread_mutex_lock(&mu);
    if (down) {
        cx = x;
        cy = y;
        running = 1;
        if (!alive) {
            pthread_t t;
            pthread_attr_t at;
            pthread_attr_init(&at);
            pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED);
            alive = 1;
            if (pthread_create(&t, &at, loop, 0) != 0) {
                alive = 0;
                running = 0;
                rc = 2;
            }
            pthread_attr_destroy(&at);
        }
    } else {
        running = 0;
    }
    pthread_mutex_unlock(&mu);
    return rc;
}
