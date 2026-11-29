#ifndef CONFIG_H
#define CONFIG_H

#include <stdbool.h>

#include "array.adt.h"

typedef enum {
   StdoptUnknown,
   StdoptSpl01,
   StdoptCor27
} stdopt_t;

typedef enum {
   LngoptUnknown,
   LngoptEn,
   LngoptKo
} lngopt_t;

typedef enum {
   TgtoptUnknown,
   TgtoptC
} tgtopt_t;

typedef struct config {
   array_t *srcnames;
   bool hlp;
   bool dbg;
   bool kwi;
   size_t vsn;
   bool dmp;
   bool opt;
   bool drt;
   bool vbs;
   bool drn;
   unsigned int job;
   char *out;
   stdopt_t std;
   lngopt_t lng;
   tgtopt_t tgt;
   bool asmbly;
   bool disasm;
   bool pdt;
   bool w_kc;
   bool w_bp;
} config_t;

bool init_config(compile_ctx_t *cctx);

void destroy_config(compile_ctx_t *cctx);

bool apply_config(compile_ctx_t *cctx);

extern config_t cfg;

#endif
