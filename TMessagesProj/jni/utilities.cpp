#include <jni.h>
#include <sys/stat.h>
#include <climits>
#include <dlfcn.h>
#include <malloc.h>
#include <unistd.h>
#include <string>

#ifndef M_PURGE
#define M_PURGE (-101)
#endif


thread_local static char buf[PATH_MAX + 1];

extern "C" JNIEXPORT jstring Java_org_telegram_messenger_Utilities_readlink(JNIEnv *env, jclass clazz, jstring path) {
    const char *fileName = env->GetStringUTFChars(path, NULL);
    ssize_t result = readlink(fileName, buf, PATH_MAX);
    jstring value = 0;
    if (result != -1) {
        buf[result] = '\0';
        value = env->NewStringUTF(buf);
    }
    env->ReleaseStringUTFChars(path, fileName);
    return value;
}

extern "C" JNIEXPORT jboolean Java_org_telegram_messenger_Utilities_purgeNativeMemory(JNIEnv *env, jclass clazz) {
    using MalloptFn = int (*)(int, int);
    static MalloptFn mallopt_fn = []() -> MalloptFn {
        void *sym = dlsym(RTLD_DEFAULT, "mallopt");
        if (sym == nullptr) {
            void *libc = dlopen("libc.so", RTLD_NOLOAD);
            if (libc != nullptr) {
                sym = dlsym(libc, "mallopt");
                dlclose(libc);
            }
        }
        return reinterpret_cast<MalloptFn>(sym);
    }();
    if (mallopt_fn != nullptr && mallopt_fn(M_PURGE, 0) == 1) {
        return JNI_TRUE;
    }
    return JNI_FALSE;
}

extern "C" JNIEXPORT jstring Java_org_telegram_messenger_Utilities_readlinkFd(JNIEnv *env, jclass clazz, int fd) {
    std::string path = "/proc/self/fd/";
    path += fd;
    ssize_t result = readlink(path.c_str(), buf, PATH_MAX);
    jstring value = 0;
    if (result != -1) {
        buf[result] = '\0';
        value = env->NewStringUTF(buf);
    }
    return value;
}
