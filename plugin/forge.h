// The part of the Forge plugin API (1.5.1 and later) this plugin uses.
#pragma once

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef _Bool bool;
#define true 1
#define false 0

#define EXPORT __attribute__((visibility("default")))

typedef struct {
    u16 major, minor, patch;
    char name[64];
} ForgePluginInfo;

typedef struct {
    u32 target, replacement, original;
    u32 reserved[3];
} ForgeHook;

enum { LOG_DEBUG = 0, LOG_INFO = 1, LOG_WARN = 2, LOG_ERROR = 3 };

// original: receives a trampoline to the hooked function, 0 if the hook failed.
extern void forge_hook_create(ForgeHook *hook, u32 target, u32 replacement, u32 *original);
extern u32 forge_mem_getMainTextAddr(void);
extern void forge_log(int level, const char *fmt, ...);
