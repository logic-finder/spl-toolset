#ifndef DBHANDLER_H
#define DBHANDLER_H

/************
 * INCLUDES *
 ************/

#include <stdbool.h>

#include "config.h"

/************
 * TYPEDEFS *
 ************/

// `dbhdlr_ctx_t` is an incomplete type.
typedef struct dbhdlr_ctx dbhdlr_ctx_t;

typedef bool querier_rec_A(dbhdlr_ctx_t *dctx, const char *key);

typedef bool querier_rec_B(dbhdlr_ctx_t *dctx, const char *key, int *ret);

/**************
 * PROTOTYPES *
 **************/

dbhdlr_ctx_t *dbload(config_t *cfg);

void dbunload(dbhdlr_ctx_t *dctx);

querier_rec_A query_name;

querier_rec_A query_adj;

querier_rec_B query_noun;

querier_rec_B query_comp;

querier_rec_A query_adj_lower;

querier_rec_B query_comp_lower;

#endif
