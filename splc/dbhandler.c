#include "dbhandler.h"
#include "dbhandler.internals.h"

static dbhdlr_ctx_t *create_dbhdlr_ctx(void) {
   dbhdlr_ctx_t *dctx;

   // Init dctx
   if (!(dctx = malloc(sizeof *dctx))) {
      goto err;
   }

   for (size_t i = 0; i < SECTNUM; i++) {
      dctx->secpos[i] = 0;
      dctx->ecnts [i] = 0;
      dctx->secpos[i] = NULL;
   }

   dctx->why = "unknown reason";
   dctx->le = isle();
   dctx->be = !dctx->le;
   dctx->db = NULL;

   return dctx;

err:
   return NULL;
}

extern dbhdlr_ctx_t *dbload(config_t *cfg) {
   bool stat = false;
   bool fopened = false;

   dbhdlr_ctx_t *dctx;

   // Init dctx
   if (!(dctx = create_dbhdlr_ctx())) {
      report_error("failed to create dctx");
      return NULL;  // nothing to cleanup; early return
   }

   // Open words.spldb
   if (!(dctx->db = fopen_safe(DBFILENAME, "rb", &fopened))) {
      dctx->why = "failed to open words.spldb";
      goto cleanup;
   }

   // Validate db & read metadata
   if (!dbcheck(dctx)) {
      goto cleanup;
   }

   // Load all sections
   if (!load_sections(dctx)) {
      goto cleanup;
   }

   // Notify the end of work
   if (cfg->vbs) {
      (void) log(
         ENPREFIX "loaded the database " Cbyellow DBFILENAME Creset " ("
         Cbwhite "%d" Creset " names, " Cbwhite "%d" Creset " adjs, "
         Cbwhite "%d" Creset " nouns, " Cbwhite "%d" Creset " cmps)\n",
         dctx->ecnts[SECTKIND_NAME], dctx->ecnts[SECTKIND_ADJ],
         dctx->ecnts[SECTKIND_NOUN], dctx->ecnts[SECTKIND_COMP]
      );
   }

   // Cleanup can fail
   stat = true;

   /* The order of cleanup is very important:
    * fclose_wrap() presumes fopen() has been successful.
    */
cleanup:
   if (!fopened) {
      goto end;
   }
   if (!fclose_wrap(dctx->db)) {
      stat = false;
      dctx->why = "failed to fclose words.spldb";
      goto end;
   }

end:
   if (!stat) {
      goto err;
   }

   return dctx;

err:
   report_error(dctx->why);
   return NULL;
}

extern void dbunload(dbhdlr_ctx_t *dctx) {
   if (!dctx) {
      goto done;
   }

   for (size_t i = 0; i < SECTNUM; i++) {
      free(dctx->sects[i]);
   }
   free(dctx);

done:
   return;
}

extern bool query_name(dbhdlr_ctx_t *dctx, const char *key) {
   void *record = bsearch(
      key,
      dctx->sects[SECTKIND_NAME],
      dctx->ecnts[SECTKIND_NAME],
      NAME_DTSIZ,
      compare_rec_A
   );

   if (!record) {
      goto not_found;
   }

   return true;

not_found:
   return false;
}

extern bool query_adj(dbhdlr_ctx_t *dctx, const char *key) {
   void *record = bsearch(
      key,
      dctx->sects[SECTKIND_ADJ],
      dctx->ecnts[SECTKIND_ADJ],
      ADJ_DTSIZ,
      compare_rec_A
   );

   if (!record) {
      goto not_found;
   }

   return true;

not_found:
   return false;
}

extern bool query_noun(dbhdlr_ctx_t *dctx, const char *key, int *ret) {
   void *record = bsearch(
      key,
      dctx->sects[SECTKIND_NOUN],
      dctx->ecnts[SECTKIND_NOUN],
      NOUN_DTSIZ,
      compare_rec_B
   );

   if (!record) {
      goto not_found;
   }

   if (ret) {
      *ret = ((char *) record)[0];
   }
   return true;

not_found:
   return false;
}

extern bool query_comp(dbhdlr_ctx_t *dctx, const char *key, int *ret) {
   void *record;

   record = bsearch(
      key,
      dctx->sects[SECTKIND_COMP],
      dctx->ecnts[SECTKIND_COMP],
      COMP_DTSIZ,
      compare_rec_B
   );

   if (!record) {
      goto not_found;
   }

   if (ret) {
      *ret = ((char *) record)[0];
   }
   return true;

not_found:
   return false;
}

extern bool query_adj_lower(
   dbhdlr_ctx_t *dctx,
   const char *key,
   bool *query_stat
) {
   bool stat = false;

   char *tmp;

   if (!(tmp = tolower_str(key))) {
      goto cleanup;
   }

   *query_stat = query_adj(dctx, tmp);

   stat = true;

cleanup:
   free(tmp);

   if (!stat) {
      goto err;
   }

   return true;

err:
   return false;
}

extern bool query_comp_lower(
   dbhdlr_ctx_t *dctx,
   const char *key,
   int *ret,
   bool *query_stat
) {
   bool stat = false;

   char *tmp;

   if (!(tmp = tolower_str(key))) {
      goto cleanup;
   }

   *query_stat = query_comp(dctx, tmp, ret);

   stat = true;

cleanup:
   free(tmp);

   if (!stat) {
      goto err;
   }

   return true;

err:
   return false;
}

static bool dbcheck(dbhdlr_ctx_t *dctx) {
   // Check metadata section header
   if (!check_mtdt_hd(dctx)) {
      goto err;
   }

   // Check metadata section archive flag
   if (!check_mtdt_af(dctx)) {
      goto err;
   }

   // Read section positions at once
   if (!read_secpos(dctx)) {
      goto err;
   }

   // Check section headers & read entry counts, one after another
   if (!check_sections(dctx)) {
      goto err;
   }

   // Update section positions
   update_secpos(dctx);

   return true;

err:
   return false;
}

static bool check_mtdt_hd(dbhdlr_ctx_t *dctx) {
   uint32_t header;

   if (!fread_safe(&header, MTDT_HD, 1, dctx->db)) {
      dctx->why = "failed to read metadata section header";
      goto err;
   }
   if (dctx->le) {
      header = endrev32(header);
   }
   if (header != HEADER_METADATA) {
      dctx->why = "corrupted database";
      goto err;
   }

   return true;

err:
   return false;
}

static bool check_mtdt_af(dbhdlr_ctx_t *dctx) {
   uint8_t af;

   if (!fread_safe(&af, MTDT_AF, 1, dctx->db)) {
      dctx->why = "failed to read section archive flag";
      goto err;
   }
   if (af == Arcflg_t) {
      dctx->why = "archived database; restore it first";
      goto err;
   }

   return true;

err:
   return false;
}

static bool read_secpos(dbhdlr_ctx_t *dctx) {
   if (!fread_safe(dctx->secpos, MTDT_SP, SECTNUM, dctx->db)) {
      dctx->why = "failed to read section positions";
      goto err;
   }
   if (dctx->be) {
      for (size_t i = 0; i < SECTNUM; i++) {
         dctx->secpos[i] = endrev32(dctx->secpos[i]);
      }
   }

   return true;

err:
   return false;
}

static bool check_secthead(
   dbhdlr_ctx_t *dctx,
   sectkind_t kind,
   int hdsiz,
   uint32_t against
) {
   uint32_t header;

   if (fseek(dctx->db, dctx->secpos[kind], SEEK_SET)) {
      dctx->why = "failed to fseek the requested section header";
      goto err;
   }

   if (!fread_safe(&header, hdsiz, 1, dctx->db)) {
      dctx->why = "failed to read the requested header size";
      goto err;
   }

   if (dctx->le) {
      header = endrev32(header);
   }

   if (header != against) {
      dctx->why = "the requested header seems corrupted";
      goto err;
   }

   return true;

err:
   return false;
}

static bool read_ecnt(dbhdlr_ctx_t *dctx, sectkind_t kind, int ecntsiz) {
   if (!fread_safe(&dctx->ecnts[kind], ecntsiz, 1, dctx->db)) {
      dctx->why = "failed to read the requested element count";
      goto err;
   }

   if (dctx->be) {
      dctx->ecnts[kind] = endrev32(dctx->ecnts[kind]);
   }

   return true;

err:
   return false;
}

static bool check_sections(dbhdlr_ctx_t *dctx) {
   typedef struct {
      sectkind_t     kind;
      size_t         hdsiz;
      unsigned long  magic;
      size_t         ecnt;
   } mapper_t;

   static const mapper_t maps[] = {
   /*   .kind           .hdsiz    .magic            .ecnt   */
      { SECTKIND_NAME , NAME_HD , HEADER_NAMESECT , NAME_EC },
      { SECTKIND_ADJ  , ADJ_HD  , HEADER_ADJSECT  , ADJ_EC  },
      { SECTKIND_NAME , NAME_HD , HEADER_NAMESECT , NAME_EC },
      { SECTKIND_COMP , COMP_HD , HEADER_COMPSECT , COMP_EC }
   };
   static const maps_len = ARRLEN(maps);

   const mapper_t *map;

   for (size_t i = 0; i < maps_len; i++) {
      map = &maps[i];

      if (!check_secthead(dctx, map->kind, map->hdsiz, map->magic)) {
         goto err;
      }
      if (!read_ecnt(dctx, map->kind, map->ecnt)) {
         goto err;
      }
   }

   return true;

err:
   return false;
}

static void update_secpos(dbhdlr_ctx_t *dctx) {
   typedef struct {
      sectkind_t  kind;
      size_t      mtdtsiz;
   } mapper_t;

   static const mapper_t maps[] = {
      { SECTKIND_NAME , NAME_MTDTSIZ },
      { SECTKIND_ADJ  , ADJ_MTDTSIZ  },
      { SECTKIND_NOUN , NOUN_MTDTSIZ },
      { SECTKIND_COMP , COMP_MTDTSIZ }
   };
   static const maps_len = ARRLEN(maps);

   const mapper_t *map;

   for (size_t i = 0; i < maps_len; i++) {
      map = &maps[i];
      dctx->secpos[map->kind] += map->mtdtsiz;
   }

   return true;
}

static bool load_sections(dbhdlr_ctx_t *dctx) {
   typedef struct {
      sectkind_t  kind;
      size_t      dtsiz;
   } mapper_t;

   static const mapper_t maps[] = {
      { SECTKIND_NAME , NAME_DTSIZ },
      { SECTKIND_ADJ  , ADJ_DTSIZ  },
      { SECTKIND_NOUN , NOUN_DTSIZ },
      { SECTKIND_COMP , COMP_DTSIZ }
   };
   static const maps_len = ARRLEN(maps);

   const mapper_t *map;

   for (size_t i = 0; i < maps_len; i++) {
      map = &maps[i];
      if (!load_section(dctx, map->kind, map->dtsiz)) {
         goto err;
      }
   }

   return true;

err:
   return false;
}

static bool load_section(dbhdlr_ctx_t *dctx, sectkind_t kind, size_t esiz) {
   if (!(dctx->sects[kind] = malloc(dctx->ecnts[kind] * esiz))) {
      dctx->why = "failed to malloc for the requested section";
      goto err;
   }

   if (fseek(dctx->db, dctx->secpos[kind], SEEK_SET)) {
      dctx->why = "failed to fseek the requested section";
      goto err;
   }

   if (!fread_safe(dctx->sects[kind], esiz, dctx->ecnts[kind], dctx->db)) {
      dctx->why = "failed to fread the requested section";
      goto err;
   }

   return true;

err:
   free(dctx->sects[kind]);
   return false;
}

static int compare_rec_A(const void *key, const void *elem) {
   // elem - a pointer to an element of type record_B

   /* record_A Structure:
    *    length of string (1 byte) + string (64 bytes)
    */

   const char *e, *str;

   e = elem;  // Treat elem as a (char *)
   str = e + 1;

   // Note: DT_S == 64
   return strncmp((char *) key, str, 64);
}

static int compare_rec_B(const void *key, const void *elem) {
   // elem - a pointer to an element of type record_B

   /* record_B Structure:
    *    kind (1 byte) + length (1 byte) + string (64 bytes)
    */

   const char *e, *str;

   e = elem;  // Treat elem as a (char *)
   str = e + 2;

   // Note: DT_S == 64
   return strncmp((char *) key, str, 64);
}

static inline void report_error(const char *reason) {
   (void) fprintf(
      stderr,
      "fatal: something went wrong while handling DB:\n"
      Cbwhite "   %s.\n" Creset
      "The program is to be stopped.\n",
      reason
   );
}
