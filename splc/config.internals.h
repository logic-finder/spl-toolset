#ifndef CONFIG_INTERNALS_H
#define CONFIG_INTERNALS_H

#include <stdio.h>
#include <stdlib.h>

#include "common.h"
#include "global.h"
#include "config.h"
#include "wrappers.h"
#include "strutils.h"
#include "argp_drivers.h"

typedef struct {
   list_t *ptrace;
   const char *perr;
   panic_handler *phdlr;
   void *pnctx;
} cfg_ctx_t;

static cfg_ctx_t *create_fctx(compile_ctx_t *cctx);

static void destroy_fctx(cfg_ctx_t *fctx);

static bool print_manpage(cfg_ctx_t *fctx);

static bool print_version(cfg_ctx_t *fctx);

static inline bool easter_egg(cfg_ctx_t *fctx);

static void panic_print_manpage(compile_ctx_t *cctx);

/*==================*
 | EXTERN VARIABLES |
 *==================*/

// In light of config being invariant, I declared it external
config_t cfg = {0};

#endif
