#ifndef CONFIG_INTERNALS_H
#define CONFIG_INTERNALS_H

/************
 * INCLUDES *
 ************/

#include <stdio.h>
#include <stdlib.h>

#include "common.h"
#include "global.h"
#include "config.h"
#include "wrappers.h"
#include "strutils.h"
#include "argp_drivers.h"

/************
 * TYPEDEFS *
 ************/

typedef struct {
   list_t *ptrace;
   const char *perr;
   panic_handler *phdlr;
   void *pnctx;
} cfg_ctx_t;

/**************
 * PROTOTYPES *
 **************/

static cfg_ctx_t *create_cfg_ctx(compile_ctx_t *cctx);

static void destroy_cfg_ctx(cfg_ctx_t *fctx);

static bool print_manpage(cfg_ctx_t *fctx);

static bool print_version(cfg_ctx_t *fctx);

static inline bool easter_egg(cfg_ctx_t *fctx);

static void panic_print_manpage(compile_ctx_t *cctx);

/**********************
 * EXTERNAL VARIABLES *
 **********************/

// In light of config being invariant, I declared it external
// 그냥 splc.c로 이관하자
config_t cfg;

#endif
