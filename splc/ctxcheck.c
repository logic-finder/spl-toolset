#include "ctxcheck.h"
#include "ctxcheck.internals.h"

// TODO: conjugation이 제대로 됐는지같은걸 검사하도록 하자 (이건 warning을 띄워야 할듯)
// TODO: 미선언이름사용, 이름중복선언, scene/act 중복선언 같은것을 체크
// + I II III ... 넘버링이 순서대로 되는지

extern compile_statcode_t ctxcheck(compile_ctx_t *cctx) {
   compile_statcode_t stat = CompileStatError;

   /* `octx` contains many variables and the pointer
    *  to octx is passed to other functions
    */
   ctxcheck_ctx_t *octx;

   // Create ctxcheck context
   if (!(octx = create_ctxcheck_ctx(cctx))) {
      PTRACE(cctx);
      return false;  // nothing to cleanup; early return
   }

   // Notify the start of the work
   if (cctx->cfg->vbs) {
      (void) log(ENPREFIX "context-checking... ");
   }

   // Check for warnings
   if (!check_warnings(octx)) {
      goto cleanup;
   }

   if (octx->warncnt > 0) {
      report_warnings(octx);
   }

   // Check for errors
   if (!check_errors(octx)) {
      stat = CompileStatHalted;
      goto cleanup;
   }

   if (octx->errcnt > 0) {
      report_errors(octx);
      goto cleanup;
   }

   // Notify the end of the work
   if (cctx->cfg->vbs) {
      (void) log(Cgreen "done!\n" Creset);
   }

   stat = CompileStatOk;

cleanup:
   if (!stat) {
      PH_COPY(cctx, octx);
      PTRACE(cctx);
   }
   arena_free_fallback(cctx->arena, octx->warns);
   arena_free_fallback(cctx->arena, octx->errs);
   free(octx);

   if (!stat) {
      goto err;
   }

   return true;

err:
   return false;
}

static ctxcheck_ctx_t *create_ctxcheck_ctx(compile_ctx_t *cctx) {
   ctxcheck_ctx_t *octx;

   if (!(octx = malloc(sizeof *octx))) {
      cctx->perr = "failed to create ctxcheck context";
      goto err;
   }

   /*
    * Inherit cctx
    */
   octx->srcname = cctx->srcname;
   octx->cfg = cctx->cfg;
   octx->arena = cctx->arena;
   octx->ls = cctx->ls;

   octx->dp = tree_child(cctx->pt, PtSectIdxDp);
   if (!octx->dp) {
      octx->perr = "failed to fetch dp";
      goto err;
   }

   octx->nrtv = tree_child(cctx->pt, PtSectIdxNrtv);
   if (!octx->nrtv) {
      octx->perr = "failed to fetch nrtv";
      goto err;
   }

   /*
    * For tree traversal
    */
   octx->status = CtxcheckStatUnknown;
   octx->act = NULL;
   octx->scene = NULL;
   octx->t = NULL;
   octx->n = NULL;
   // dp_counters is to be alloc'ed in check_unused_dp()
   octx->dp_counters = NULL;

   /*
    * Collect errors
    */
   octx->errs = array_create(NULL, cctx->arena);
   if (!octx->errs) {
      goto err;
   }

   octx->errcnt = 0;
   octx->errcnt_max = 8;
   octx->err = (ctxcheck_err_ctx_t) {
      .act = NULL,
      .scene = NULL,
      .curr = NULL,
      .reason = "unknown error",
      .handle = NULL
   };

   /*
    * Collect warnings
    */
   octx->warns = array_create(NULL, cctx->arena);
   if (!octx->warns) {
      goto err;
   }

   octx->warncnt = 0;
   octx->warncnt_max = 8;
   octx->warn = (ctxcheck_warn_ctx_t) {
      .act = NULL,
      .scene = NULL,
      .curr = NULL,
      .reason = "unknown warning",
      .handle = NULL
   };

   /*
    * Handle panic
    */
   octx->ptrace = cctx->ptrace;
   octx->perr = "unknown panic";
   octx->phdlr = NULL;
   octx->pnctx = NULL;

   // Everything OK
   return octx;

err:
   PTRACE(octx);
   return NULL;
}

static bool check_warnings(ctxcheck_ctx_t *octx) {
   bool ret;
   ctxcheck_statcode_t stat;

   if ((stat = check_unused_dp(octx)) != CtxcheckStatOk) {
      goto classify;
   }

classify:
   switch (stat) {
      case CtxcheckStatOk         : [[fallthrough]];
      case CtxcheckStatWarncntMax : {
         ret = true;
         break;
      }
      case CtxcheckStatErr: {
         ret = false;
         break;
      }
      default: {
         octx->perr = "unexpected CtxcheckStat";
         ret = false;
         break;
      }
   }

   if (!ret) {
      PTRACE(octx);
   }

   return ret;
}

static bool check_errors(ctxcheck_ctx_t *octx) {
   bool ret;
   ctxcheck_statcode_t stat;

   if ((stat = check_invalid_goto(octx)) != CtxcheckStatOk) {
      goto classify;
   }
   if ((stat = check_empty_scene(octx)) != CtxcheckStatOk) {
      goto classify;
   }
   if ((stat = check_empty_line(octx)) != CtxcheckStatOk) {
      goto classify;
   }

classify:
   switch (stat) {
      case CtxcheckStatOk        : [[fallthrough]];
      case CtxcheckStatErrcntMax : {
         ret = true;
         break;
      }
      case CtxcheckStatErr: {
         ret = false;
         break;
      }
      default: {
         octx->perr = "unexpected CtxcheckStat";
         ret = false;
         break;
      }
   }

   if (!ret) {
      PTRACE(octx);
   }

   return ret;
}

static ctxcheck_statcode_t regerr(ctxcheck_ctx_t *octx) {
   if (!array_append(octx->errs, &octx->err, sizeof octx->err)) {
      return CtxcheckStatErr;
   }

   octx->errcnt++;

   return (octx->errcnt < octx->errcnt_max)
      ? CtxcheckStatOk
      : CtxcheckStatErrcntMax;
}

static ctxcheck_statcode_t regwarn(ctxcheck_ctx_t *octx) {
   if (!array_append(octx->warns, &octx->warn, sizeof octx->warn)) {
      return CtxcheckStatErr;
   }

   octx->warncnt++;

   return (octx->warncnt < octx->warncnt_max)
      ? CtxcheckStatOk
      : CtxcheckStatWarncntMax;
}

static void report_errors(ctxcheck_ctx_t *octx) {
   const size_t errs_cnt = array_size(octx->errs);

   ctxcheck_err_ctx_t *errctx;

   for (size_t i = 0; i < errs_cnt; i++) {
      errctx = array_peek(octx->errs, i);
      (*errctx->handle)(octx, errctx, i);
   }

   if (octx->errcnt == octx->errcnt_max) {
      (void) log("Error count reached max. Aborting.\n");
   }
}

static void report_warnings(ctxcheck_ctx_t *octx) {
   const size_t warns_cnt = array_size(octx->warns);

   ctxcheck_warn_ctx_t *warnctx;

   for (size_t i = 0; i < warns_cnt; i++) {
      warnctx = array_peek(octx->warns, i);
      (*warnctx->handle)(octx, warnctx, i);
   }

   if (octx->warncnt == octx->warncnt_max) {
      (void) log("Warning count reached max. Warning check stopped.\n");
   }
}

static inline bool route_act(ctxcheck_ctx_t *octx) {
   octx->act = octx->t;
   return true;
}

static inline bool route_scene(ctxcheck_ctx_t *octx) {
   octx->scene = octx->t;
   return true;
}

static ctxcheck_statcode_t check_invalid_goto(ctxcheck_ctx_t *octx) {
   octx->status = CtxcheckStatOk;

   // octx->status will be set inside this call
   (void) tree_pre_traverse(
      octx->nrtv,
      check_invalid_goto_route,
      0,
      octx
   );

   return octx->status;
}

static bool check_invalid_goto_route(tree_t *t, size_t lv, void *ctx) {
   ctxcheck_ctx_t *octx = ctx;

   bool ret;

   (void) lv;
   octx->t = t;
   octx->n = tree_dat(octx->t);

   switch (octx->n->kind) {
      case NODEKIND_ACT: {
         ret = route_act(octx);
         break;
      }
      case NODEKIND_SCENE: {
         ret = route_scene(octx);
         break;
      }
      case NODEKIND_GOTO: {
         ret = check_invalid_goto_target(octx);
         break;
      }
      default: {
         ret = true;
         break;
      }
   }

   return ret;
}

static bool check_invalid_goto_target(ctxcheck_ctx_t *octx) {
   const nodekind_t dest = octx->n->dat.n;

   bool ret;

   switch (dest) {
      case NODEKIND_ACT: {
         ret = check_invalid_goto_target_act(octx);
         break;
      }
      case NODEKIND_SCENE: {
         ret = check_invalid_goto_target_scene(octx);
         break;
      }
      /* control never reaches default because `goto` node
       * has either NODEKIND_ACT or NODEKIND_SCENE due to
       * the way parse_goto() works
       */
      default: {
         octx->perr = "corrupted dest";
         ret = false;
      }
   }
   if (!ret) {
      goto err;
   }

   return true;

err:
   PTRACE(octx);
   octx->status = CtxcheckStatErr;
   // "return false" causes the tree traversal to be stopped
   return false;
}

static bool check_invalid_goto_target_act(ctxcheck_ctx_t *octx) {
   const size_t num_acts = tree_clen(octx->nrtv);

   const tree_t *act;
   const node_t *goto_rn_dat, *act_rn_dat;
   const char *goto_rn_str, *act_rn_str;
   size_t i;

   /* AST STRUCTURE
    *    nrtv
    *    -> act
    *          -> romnum (first child)
    *    goto
    *    -> romnum (first child)
    */

   goto_rn_dat = tree_chdat(octx->t, 0);
   goto_rn_str = goto_rn_dat->dat.s.run;

   for (i = 0; i < num_acts; i++) {
      act = tree_child(octx->nrtv, i);
      act_rn_dat = tree_chdat(act, 0);
      act_rn_str = act_rn_dat->dat.s.run;

      if (!strcmp(goto_rn_str, act_rn_str)) {
         break;
      }
   }
   if (i == num_acts) {
      goto not_found;
   }

   return true;

not_found:
   octx->err = (ctxcheck_err_ctx_t) {
      .act = octx->act,
      .scene = octx->scene,
      .curr = octx->t,
      .reason = NULL,
      .handle = ctxcheck_errhandle_invalid_goto
   };
   octx->status = regerr(octx);

   /* "Not found" is an error, but it doesn't mean
    * the tree traversal must be stopped as well.
    * We need to continue the traversal in order to
    * find whether there are more invalid gotos!
    * Therefore, we return "true" if regerr is successful.
    */

   return (octx->status == CtxcheckStatOk)
      ? true
      : false;  // CtxcheckStatErrcntMax falls here
}

static bool check_invalid_goto_target_scene(ctxcheck_ctx_t *octx) {
   const size_t act_clen = tree_clen(octx->act);

   const tree_t *scene;
   const node_t *goto_rn_dat, *scene_rn_dat;
   const char *goto_rn_str, *scene_rn_str;
   size_t i;

   /* nrtv
    * -> act...
    *    -> romnum (first child)
    *    -> scene...
    *       -> romnum (first child)
    * goto
    *    -> romnum (first child)
    */

   goto_rn_dat = tree_chdat(octx->t, 0);
   goto_rn_str = goto_rn_dat->dat.s.run;

   /* Note that `i` begins at 1 because the first child
    * of act is not scene but the act's roman numeral node
    */
   for (i = 1; i < act_clen; i++) {
      scene = tree_child(octx->act, i);
      scene_rn_dat = tree_chdat(scene, 0);
      scene_rn_str = scene_rn_dat->dat.s.run;

      if (!strcmp(goto_rn_str, scene_rn_str)) {
         break;
      }
   }
   if (i == act_clen) {
      goto not_found;
   }

   return true;

not_found:
   octx->err = (ctxcheck_err_ctx_t) {
      .act = octx->act,
      .scene = octx->scene,
      .curr = octx->t,
      .reason = NULL,
      .handle = ctxcheck_errhandle_invalid_goto
   };
   octx->status = regerr(octx);

   /* "Not found" is an error, but it doesn't mean
    * the tree traversal must be stopped as well.
    * We need to continue the traversal in order to
    * find whether there are more invalid gotos!
    * Therefore, we return "true" if regerr is successful.
    */

   return (octx->status == CtxcheckStatOk)
      ? true
      : false;  // CtxcheckStatErrcntMax falls here
}

static ctxcheck_statcode_t check_empty_scene(ctxcheck_ctx_t *octx) {
   ctxcheck_statcode_t stat = CtxcheckStatErr;

   size_t nact, nscn;
   tree_t *act, *scn;

   /* nrtv
    * -> act
    *    -> romnum (first child)
    *    -> scene
    *       -> romnum (first child)
    */

   nact = tree_clen(octx->nrtv);

   for (size_t a = 0; a < nact; a++) {
      act = tree_child(octx->nrtv, a);
      nscn = tree_clen(act);

      for (size_t s = 1; s < nscn; s++) {
         scn = tree_child(act, s);

         if (tree_clen(scn) > 1) {
            continue;
         }
         // scn.clen == 1 means this scene is empty!

         octx->err = (ctxcheck_err_ctx_t) {
            .act = act,
            .scene = scn,
            .curr = scn,
            .reason = NULL,
            .handle = ctxcheck_errhandle_empty_scene
         };
         if ((stat = regerr(octx)) == CtxcheckStatErrcntMax) {
            goto end;
         }
      }
   }

   stat = CtxcheckStatOk;

end:
   return stat;
}

static ctxcheck_statcode_t check_empty_line(ctxcheck_ctx_t *octx) {
   octx->status = CtxcheckStatOk;

   // octx->status will be set inside this call
   (void) tree_pre_traverse(
      octx->nrtv,
      check_empty_line_route,
      0,
      octx
   );

   return octx->status;
}

static bool check_empty_line_route(tree_t *t, size_t lv, void *ctx) {
   ctxcheck_ctx_t *octx = ctx;

   bool ret;

   (void) lv;
   octx->t = t;
   octx->n = tree_dat(octx->t);

   switch (octx->n->kind) {
      case NODEKIND_ACT: {
         ret = route_act(octx);
         break;
      }
      case NODEKIND_SCENE: {
         ret = route_scene(octx);
         break;
      }
      case NODEKIND_LINE: {
         ret = check_empty_line_target(octx);
         break;
      }
      default: {
         ret = true;
         break;
      }
   }

   return ret;
}

static bool check_empty_line_target(ctxcheck_ctx_t *octx) {
   /* line
    * -> char
    * -> stmt...
    */

   if (tree_clen(octx->t) > 1) {
      return true;
   }
   // clen == 1 means this line is empty!

   octx->err = (ctxcheck_err_ctx_t) {
      .act = octx->act,
      .scene = octx->scene,
      .curr = octx->t,
      .reason = "this line is empty",
      .handle = ctxcheck_errhandle_default
   };
   octx->status = regerr(octx);

   /* "Empty line" is an error, but it doesn't mean
    * the tree traversal must be stopped as well.
    * We need to continue the traversal in order to
    * find whether there are more empty lines!
    * Therefore, we return "true" if regerr is successful.
    */

   return (octx->status == CtxcheckStatOk)
      ? true
      : false;  // CtxcheckStatErrcntMax falls here
}

static ctxcheck_statcode_t check_unused_dp(ctxcheck_ctx_t *octx) {
   ctxcheck_statcode_t stat = CtxcheckStatErr;
   size_t dp_clen = tree_clen(octx->dp);

   octx->dp_counters = arena_calloc(
      octx->arena,
      dp_clen,
      sizeof *octx->dp_counters
   );
   if (!octx->dp_counters) {
      octx->perr = "failed to alloc dp_counters";
      goto cleanup;
   }

   if (!tree_pre_traverse(octx->nrtv, check_unused_dp_route, 0, octx)) {
      octx->perr = "check_unused_dp_route returned false";
      goto cleanup;
   }

   for (size_t i = 0; i < dp_clen; i++) {
      if (octx->dp_counters[i] > 0) {
         continue;
      }
      /* dp_counters[i] == 0 means this character
       * is unused throughout the spl code
       */

      // Register a warning
      octx->warn = (ctxcheck_warn_ctx_t) {
         .act = NULL,
         .scene = NULL,
         .curr = tree_child(octx->dp, i),
         // fixme maybe this hack? support ctx member instead
         .reason = (char *) i,  // to be used as charidx
         .handle = ctxcheck_warnhandle_unused_dp
      };
      if ((stat = regwarn(octx)) == CtxcheckStatWarncntMax) {
         goto cleanup;
      }
   }

   stat = CtxcheckStatOk;

cleanup:
   arena_free_fallback(octx->arena, octx->dp_counters);

   if (stat == CtxcheckStatErr) {
      PTRACE(octx);
   }

   return stat;
}

static bool check_unused_dp_route(tree_t *t, size_t lv, void *ctx) {
   ctxcheck_ctx_t *octx = ctx;

   size_t charidx;

   (void) lv;
   octx->t = t;
   octx->n = tree_dat(octx->t);

   // Filter out every nodekind except NODEKIND_CHAR
   if (octx->n->kind != NODEKIND_CHAR) {
      goto end;
   }

   // Update dp_counter for this dramatis personae
   charidx = octx->n->dat.n;
   octx->dp_counters[charidx]++;

end:
   return true;
}

static void ctxcheck_errhandle_default(
   ctxcheck_ctx_t *superctx,
   ctxcheck_err_ctx_t *errctx,
   size_t idx
) {
   serr_header(idx);
   (void) log("%s\n", errctx->reason);
   diag_template("at here", superctx, errctx->curr);
   under_scene(superctx, errctx->scene);
   under_act(superctx, errctx->act);
}

static void ctxcheck_errhandle_invalid_goto(
   ctxcheck_ctx_t *superctx,
   ctxcheck_err_ctx_t *errctx,
   size_t idx
) {
   node_t *goto_dat = tree_dat(errctx->curr);
   node_t *goto_romnum = tree_chdat(errctx->curr, 0);

   serr_header(idx);
   (void) log(
      "jump to the nonexistent " Cbmagenta "%s %s\n" Creset,
      (goto_dat->dat.n == NODEKIND_ACT) ? "Act" : "Scene",
      goto_romnum->dat.s.run
   );
   diag_template("at here", superctx, errctx->curr);
   under_scene(superctx, errctx->scene);
   under_act(superctx, errctx->act);
}

static void ctxcheck_errhandle_empty_scene(
   ctxcheck_ctx_t *superctx,
   ctxcheck_err_ctx_t *errctx,
   size_t idx
) {
   node_t *rn = tree_chdat(errctx->scene, 0);

   serr_header(idx);
   (void) log(
      "the " Cbmagenta "Scene %s" Creset " is empty\n",
      rn->dat.s.run
   );
   diag_template("defined at here", superctx, errctx->scene);
   under_act(superctx, errctx->act);
}

static void ctxcheck_warnhandle_unused_dp(
   ctxcheck_ctx_t *superctx,
   ctxcheck_err_ctx_t *errctx,
   size_t idx
) {
   node_t *chardecl_node = tree_dat(errctx->curr);
   size_t charidx = (size_t) errctx->reason;

   swarn_header(idx);
   // Assumes that name concatenation done already
   (void) log(
      Cemerald "%s" Creset " was declared as "
      Cyellow "dp[%zu]" Creset
      " but not used throughout the source file\n",
      chardecl_node->dat.s.run,
      charidx
   );
   diag_template("declared at here", superctx, errctx->curr);
}

static inline void serr_header(size_t idx) {
   (void) log(
      "\n"
      Cbred "> Semantic Error #%zu: " Creset,
      idx + 1
   );
}

static inline void swarn_header(size_t idx) {
   (void) log(
      "\n"
      Cyellow "> Semantic Warning #%zu: " Creset,
      idx + 1
   );
}

static inline void under_act(ctxcheck_ctx_t *ctx, tree_t *act) {
   under_template("Act", ctx, act);
}

static inline void under_scene(ctxcheck_ctx_t *ctx, tree_t *scene) {
   under_template("Scene", ctx, scene);
}

static void under_template(const char *kind, ctxcheck_ctx_t *ctx, tree_t *t) {
   diag_info_t di = get_di(ctx, t);
   node_t *rn = tree_chdat(t, 0);

   (void) log(
      "[%s:%zu:%zu] " Cbwhite "note:" Creset " under the "
      Cemerald "%s %s\n" Creset
      "%4d|%s",
      ctx->srcname, di.dat->lnum, di.dat->lpos,
      kind, rn->dat.s.run,
      di.dat->lnum, di.ln->run
   );
}

static void diag_template(const char *msg, ctxcheck_ctx_t *ctx, tree_t *t) {
   diag_info_t di = get_di(ctx, t);

   safe_vprintf(
      "[%s:%zu:%zu] " Cbwhite "note: " Creset "%s\n"
      "%4d|" Cbmagenta "%s" Creset,
      ctx->srcname, di.dat->lnum, di.dat->lpos, msg,
      di.dat->lnum, di.ln->run
   );
}

static diag_info_t get_di(ctxcheck_ctx_t *ctx, tree_t *t) {
   diag_info_t ret;

   ret.dat = tree_dat(t);
   ret.ln = array_peek(ctx->ls, ret.dat->lnum - 1);

   return ret;
}
