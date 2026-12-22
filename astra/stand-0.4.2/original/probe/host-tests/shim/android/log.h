#pragma once
#include <stdio.h>
#define ANDROID_LOG_WARN 5
static int __android_log_write(int i,const char *tag,const char *s){(void)i;return fprintf(stderr,"%s: %s\n",tag,s);}
