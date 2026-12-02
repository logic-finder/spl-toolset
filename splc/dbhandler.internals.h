#ifndef DBHANDLER_INTERNALS_H
#define DBHANDLER_INTERNALS_H

/************
 * INCLUDES *
 ************/

#include <stdint.h>

#include "msg.h"
#include "fatal.h"
#include "common.h"
#include "global.h"
#include "strutils.h"
#include "wrappers.h"
#include "array.adt.h"
#include "db.common.h"
#include "dbhandler.h"
#include "colorcodes.h"

/************
 * TYPEDEFS *
 ************/

typedef int comparer_t(const void *key, const void *elem);

/***********
 * STRUCTS *
 ***********/

struct dbhdlr_ctx {
   const char *why;
   bool le, be;
   FILE *db;
   uint32_t secpos[SECTNUM];  // section positions
   uint32_t ecnts [SECTNUM];  // element counts
   void *   sects [SECTNUM];  // sections
};

/**************
 * PROTOTYPES *
 **************/

static dbhdlr_ctx_t *create_dbhdlr_ctx(void);

static bool dbcheck(dbhdlr_ctx_t *dctx);

static bool check_mtdt_hd(dbhdlr_ctx_t *dctx);

static bool check_mtdt_af(dbhdlr_ctx_t *dctx);

static bool read_secpos(dbhdlr_ctx_t *dctx);

static bool check_secthead(
   dbhdlr_ctx_t *dctx,
   sectkind_t kind,
   int hdsiz,
   uint32_t against
);

static bool read_ecnt(dbhdlr_ctx_t *dctx, sectkind_t kind, int ecntsiz);

static bool check_sections(dbhdlr_ctx_t *dctx);

static void update_secpos(dbhdlr_ctx_t *dctx);

static bool load_sections(dbhdlr_ctx_t *dctx);

static bool load_section(dbhdlr_ctx_t *dctx, sectkind_t kind, size_t esiz);

static comparer_t compare_rec_A;

static comparer_t compare_rec_B;

static inline void report_error(const char *reason);

#endif
