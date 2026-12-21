#ifndef ABYSS_HAL_H
#define ABYSS_HAL_H
#include <stdint.h>
#include <stdatomic.h>
#include "runtime.h"
#define ABYSS_PRESET_BYTES 12u
typedef struct { uint8_t deform, level, enabled, mode; } AbyssParams;
typedef enum { ABYSS_HOME, ABYSS_FOCUS, ABYSS_EDIT } AbyssPage;
typedef enum { ABYSS_LEFT_TURN, ABYSS_RIGHT_TURN, ABYSS_LEFT_PRESS, ABYSS_RIGHT_PRESS, ABYSS_RIGHT_HOLD } AbyssEvent;
/* Platform functions: foreground only. Read/write a single application-owned
   record. Write must commit atomically or fail, never touch vendor storage. */
typedef struct { void *ctx; int (*load)(void*,uint8_t*,size_t); int (*save)(void*,const uint8_t*,size_t); } AbyssStorage;
typedef struct { void *ctx; void (*clear)(void*,uint16_t); void (*line)(void*,int,int,int,int,uint16_t); void (*text)(void*,int,int,const char*,uint16_t); } AbyssDisplay;
typedef struct { _Atomic uint32_t word; } AbyssMailbox;
typedef struct { AbyssRuntime runtime; uint32_t applied; } AbyssAudio;
typedef struct { AbyssParams params, saved; AbyssPage page; uint8_t selected, dirty, save_error; } AbyssUI;
/* Init before threads start. UI exclusively owns UI; audio exclusively owns
   Audio. Only mailbox shared, single atomic word, one writer, one reader. */
void abyss_ui_init(AbyssUI*,AbyssMailbox*,const AbyssStorage*);
int abyss_audio_init(AbyssAudio*,const AbyssMailbox*);
int abyss_audio_block(AbyssAudio*,const AbyssMailbox*,const float*,float*);
void abyss_ui_event(AbyssUI*,AbyssMailbox*,const AbyssStorage*,AbyssEvent,int);
/* The display adapter is intentionally omitted in the headless build. */
uint32_t abyss_pack(AbyssParams);
int abyss_unpack(uint32_t,AbyssParams*);
void abyss_preset_encode(AbyssParams,uint8_t *out);
int abyss_preset_decode(const uint8_t *in,AbyssParams*);
#endif
