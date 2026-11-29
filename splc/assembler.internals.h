#ifndef ASSEMBLER_INTERNALS_H
#define ASSEMBLER_INTERNALS_H

#include "irgen.h"
#include "common.h"
#include "global.h"
#include "tree.adt.h"
#include "wrappers.h"
#include "typecheck.h"
#include "assembler.h"

#define SPL_OPCODE_SIZ 1
#define SPL_VAR_SIZ    1
#define SPL_PERSON_SIZ SPL_INT_SIZ
#define SPL_CONST_SIZ  SPL_INT_SIZ
#define SPL_ADDR_SIZ   4

typedef struct {
   const char *destname;
   config_t *cfg;
   FILE *fp;
   bool le, be;
   spl_uint_t offset;
   uint32_t s2p, s3p;
   tree_t *nrtv;
   array_t *ls;
   size_t lc;
   tree_t *t;
   irnode_t *n;
   list_t *ptrace;
   const char *perr;
   panic_handler *phdlr;
   void *pnctx;
} asm_ctx_t;

typedef bool writer_t(asm_ctx_t *actx);

static bool init_asm_ctx(compile_ctx_t *cctx, asm_ctx_t *actx);

static bool write2dest(asm_ctx_t *actx);

static tree_callback_t setoffset_route;
static tree_callback_t write_route;
static tree_callback_t write_dbginfo_route;

static writer_t write_set;
static writer_t write_enterlike;
static writer_t write_paramless_opcode;
static writer_t write_pushlike;
static writer_t write_binary_op;
static writer_t write_unary_op;
static writer_t write_goto;
static writer_t write_jumplike;

static tree_t *find_nearest_opcode(
   asm_ctx_t *actx,
   tree_t *root,
   size_t a,
   size_t s,
   size_t b
);

static bool write_debug_info(asm_ctx_t *actx);
static bool write_srcfile(asm_ctx_t *actx);
static bool write_header(asm_ctx_t *actx);

#endif
