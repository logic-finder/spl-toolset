#ifndef PARSE_H
#define PARSE_H

/************
 * INCLUDES *
 ************/

#include <stdbool.h>

#include "splc.h"
#include "tree.adt.h"
#include "argparse.h"
#include "array.adt.h"

/**********
 * MACROS *
 **********/

// fixme: rename meaningfully
#define TREE_CHDAT(t,i) ((node_t *) tree_chdat((t),(i)))

/************
 * TYPEDEFS *
 ************/

typedef enum nodekind {
   /* Note: NODEKIND__FINALE is compared to the return
      value of setjmp() in parse(). Thus, it can't be 0 */

   /* 000 Misc. */
   NODEKIND__FINALE = 1,  /* MUST NOT BE ZERO! */
   NODEKIND__NAO,
   NODEKIND__DEPEND,
   NODEKIND__UNKNOWN,
   NODEKIND__ERROR,

   /* 100 General */
   NODEKIND_ROOT = 100,
   NODEKIND_DATA,
   NODEKIND_ROMNUM,
   NODEKIND_SUBJ,
   NODEKIND_CONST,
   NODEKIND_ADJ,
   NODEKIND_ZERO,
   NODEKIND_PNOUN,
   NODEKIND_NNOUN,
   NODEKIND_AFFIRM,
   NODEKIND_NEGATE,
   NODEKIND_CONSEQ,
   NODEKIND_LHS,
   NODEKIND_RHS,
   NODEKIND_P1,
   NODEKIND_P2,
   NODEKIND_P3,
   NODEKIND_EQ,
   NODEKIND_INEQ,
   NODEKIND_GT,
   NODEKIND_LT,

   /* 200 Structure */
   NODEKIND_TITLE = 200,
   NODEKIND_DP,
   NODEKIND_CHDECL,
   NODEKIND_NRTV,
   NODEKIND_ACT,
   NODEKIND_SCENE,
   NODEKIND_ENTER,
   NODEKIND_EXIT,
   NODEKIND_EXEUNT,
   NODEKIND_CHAR,
   NODEKIND_LINE,
   NODEKIND_ASGN1,
   NODEKIND_ASGN2,
   NODEKIND_ASGN3,
   NODEKIND_OUT_N,
   NODEKIND_OUT_C,
   NODEKIND_IN_N,
   NODEKIND_IN_C,
   NODEKIND_GOTO,
   NODEKIND_COND,
   NODEKIND_IF,
   NODEKIND_PUSH,
   NODEKIND_POP,

   /* 300 Operator */
   NODEKIND_SUM = 300,
   NODEKIND_DIFF,
   NODEKIND_PROD,
   NODEKIND_QUOT,
   NODEKIND_REM,
   NODEKIND_SQRT,
   NODEKIND_SQUR,
   NODEKIND_CUBE,
   NODEKIND_2X,
   NODEKIND_FACT
} nodekind_t;

/* `dat` - an union; either an int or a string structure
 *    - `.n` - treats the union as an int value
 *    - `.s` - treats the union as a string structure
 *       - `.run` - a string
 *       - `.len` - the length of the string
 *
 * `kind` - kind of node
 * `lnum` - the line number to which this node belongs
 * `lpos` - the position in the line
 */
typedef struct node {
   enum {
      DATKIND_INT,
      DATKIND_STR
   } datkind;
   union {
      int n;
      struct {
         char *run;
         int len;
      } s;
   } dat;
   nodekind_t kind;
   size_t lnum, lpos;
} node_t;

typedef enum {
   PtSectIdxTitle = 0,
   PtSectIdxDp    = 1,
   PtSectIdxNrtv  = 2
} pt_sect_idx_t;

/**************
 * PROTOTYPES *
 **************/

bool parse(compile_ctx_t *cctx);

[[maybe_unused]]
void showpt(compile_ctx_t *cctx);

[[deprecated("region-based memory management has been introduced")]]
void destroy_pt(compile_ctx_t *cctx);

#endif
