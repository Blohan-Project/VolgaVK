#pragma once
#include <jni.h>
typedef struct ANativeWindow ANativeWindow;
static ANativeWindow *ANativeWindow_fromSurface(JNIEnv *e,jobject o){(void)e;(void)o;return (ANativeWindow*)1;}
static void ANativeWindow_release(ANativeWindow *w){(void)w;}
static int ANativeWindow_getWidth(ANativeWindow *w){(void)w;return 480;}
static int ANativeWindow_getHeight(ANativeWindow *w){(void)w;return 270;}
