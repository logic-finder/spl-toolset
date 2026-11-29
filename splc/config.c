#include "config.h"
#include "config.internals.h"

//=============================
// fixme: cctx->perr 를 바로 수정하지 말고, 내부적으로 별도 변수를 정의했다가 copy하기
//=============================

static cfg_ctx_t *create_fctx(compile_ctx_t *cctx) {
   cfg_ctx_t *fctx;

   // Init fctx
   if (!(fctx = malloc(sizeof *fctx))) {
      cctx->perr = "failed to create fctx";
      goto err;
   }

   fctx->perr = NULL;
   fctx->phdlr = NULL;
   fctx->pnctx = NULL;

   return fctx;

err:
   PTRACE(cctx);
   return NULL;
}

static void destroy_fctx(cfg_ctx_t *fctx) {
   free(fctx);
}

extern bool init_config(compile_ctx_t *cctx) {
   bool stat = false;

   cfg_ctx_t *fctx;

   if (!(fctx = create_fctx(cctx))) {
      goto cleanup;
   }

   // To be freed later in destroy_config
   if (!(cctx->cfg->source_files = array_create(NULL, NULL))) {
      fctx->perr = "failed to create cfg->srcs";
      goto cleanup;
   }

   cctx->cfg->vsn = 0;
   cctx->cfg->job = 1;
   cctx->cfg->std = StdoptSpl01;
   cctx->cfg->lng = LngoptEn;

   stat = true;

cleanup:
   if (!stat) {
      PH_COPY(cctx, fctx);
      PTRACE(cctx);
   }
   destroy_fctx(fctx);

   return stat;
}

extern void destroy_config(compile_ctx_t *cctx) {
   free(cctx->cfg->out);
   array_destroy(cctx->cfg->source_files);
}

extern bool apply_config(compile_ctx_t *cctx) {
   bool stat = false;

   cfg_ctx_t *fctx;

   // Init fctx
   if (!(fctx = create_fctx(cctx))) {
      goto cleanup;
   }

   // Check for -hvvv first
   if (cctx->cfg->hlp && cctx->cfg->vsn >= 3) {
      if (!easter_egg(fctx)) {
         goto cleanup;
      }
   }

   // --help specified?
   if (cctx->cfg->hlp) {
      if (!print_manpage(fctx)) {
         goto cleanup;
      }
   }

   // --version specified?
   if (cctx->cfg->vsn) {
      if (!print_version(fctx)) {
         goto cleanup;
      }
   }

   // source files are not specified?
   if (0 == array_size(cctx->cfg->source_files)) {
      cctx->perr = "empty cfg->srcs";
      goto cleanup;
   }

   // --pedantic: enables all -W flags
   if (cctx->cfg->pdt) {
      cctx->cfg->w_kc = true;
      cctx->cfg->w_bp = true;
   }

   // --output: the output file name defaults to a.out
   if (!cctx->cfg->out) {
      // To be freed later in destroy_config
      if (!(cctx->cfg->out = strdup("a.out"))) {
         cctx->perr = "failed to strdup a.out";
         goto cleanup;
      }
   }

   stat = true;

cleanup:
   if (!stat) {
      PH_COPY(cctx, fctx);
      PTRACE(cctx);
   }
   destroy_fctx(fctx);

   return stat;
}

static bool print_manpage(cfg_ctx_t *fctx) {
   static const char *manpage_dir = "/usr/local/share/splc/splc.1.txt";

   bool stat = false;
   bool fopened = false;

   FILE *fp;
   int ch;

   // Setup panic handlers
   fctx->phdlr = panic_print_manpage;
   fctx->pnctx = manpage_dir;

   // Open manpage
   if (!(fp = fopen_safe(manpage_dir, "r", &fopened))) {
      fctx->perr = "failed to fopen";
      goto cleanup;
   }

   // Print manpage
   while ((ch = fgetc(fp)) != EOF) {
      if (fputc(stdout, ch) == EOF) {
         fctx->perr = "failed to fputc";
         goto cleanup;
      }
   }
   if (ferror(fp)) {
      fctx->perr = "ferror happened";
      goto cleanup;
   }

   stat = true;

   /* The order is important here:
    * fclose_wrap presumes that fopen has been successful.
    */
cleanup:
   if (!fopened) {
      goto err;
   }
   if (!fclose_wrap(fp)) {
      fctx->perr = "failed to fclose";
      goto err;
   }

   if (!stat) {
      goto err;
   }

   return true;

err:
   PTRACE(fctx);
   return false;
}

static bool print_version(cfg_ctx_t *fctx) {
   static const char *version = "v0.0.0";
   static const char *homepage = "https://github.com/logic-finder/spl-toolset";

   (void) fctx;

   if (cfg.vsn >= 1) {
      (void) log(EXECNAME " %s\n", version);
   }

   if (cfg.vsn >= 2) {
      (void) log("homepage: " Cul "%s\n" Creset, homepage);
   }

   return true;
}

static inline bool easter_egg(cfg_ctx_t *fctx) {
   (void) fctx;
   (void) log("끝없이 높은 하늘로 한없이 넓은 바다로\n");
   return true;
}

static void panic_print_manpage(compile_ctx_t *cctx) {
   const char *filename = cctx->pnctx;

   (void) fprintf(
      stderr,
      "%s: %s",
      cctx->perr,
      filename
   );
}
