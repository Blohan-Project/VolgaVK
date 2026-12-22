/* SPDX-License-Identifier: MIT */
#pragma once
#include <stdint.h>
void trace_debug(const char *message);
void trace_call(const char *name, int phase);
#define VK_DO(f,...) do { trace_call(#f,0); f(__VA_ARGS__); trace_call(#f,1); } while(0)
#define VK_RET(dst,f,...) do { trace_call(#f,0); (dst) = f(__VA_ARGS__); trace_call(#f,1); } while(0)
