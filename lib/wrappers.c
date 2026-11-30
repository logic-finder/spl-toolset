#include "wrappers.h"
#include "wrappers.internals.h"

/************
 * stdlib.h *
 ************/

/* inline */

[[deprecated]]
extern void *safe_realloc2x(void *orig, size_t *siz);

extern void safe_malloc_set_callback(safe_malloc_cb_t *cb) {
   safe_malloc_callback = cb;
}

static void safe_malloc_cb_default(int errcode, size_t sz) {
   (void) errcode;
   fprintf(stderr, "fatal: failed to allocate %zu\n", sz);
}

extern void *safe_malloc(size_t siz) {
   void *ret;

   if (siz == 0) {
      return NULL;
   }

   if ((ret = malloc(siz)) == NULL) {
      if (safe_malloc_callback) {
         safe_malloc_callback(errno, siz);
      }
      exit(EXIT_FAILURE);
   }

   return ret;
}

extern void *safe_realloc2x_arr(void *orig_arr, size_t *cnt, size_t esiz) {
   size_t new_cnt;
   void *ret;

   // TODO: overflow check; see realloc (3)
   new_cnt = (*cnt) * 2;

   if (orig_arr == NULL) {
      if (*cnt == 0 || esiz == 0) {
         return NULL;
      }
      return safe_malloc(new_cnt * esiz);
   }

   /* orig_arr != NULL */

   if (*cnt == 0 || esiz == 0) {
      free(orig_arr);
      return NULL;
   }

   /* both cnt and esiz are not 0 */
   if ((ret = realloc(orig_arr, new_cnt * esiz)) == NULL) {
      fatal("realloc error");
   }

   return ret;
}

extern void *safe_calloc(size_t n, size_t siz) {
   void *ret;

   if (n == 0 || siz == 0) {
      return NULL;
   }

   if ((ret = calloc(n, siz)) == NULL) {
      if (safe_malloc_callback) {
         safe_malloc_callback(errno, siz);
      }
      exit(EXIT_FAILURE);
   }

   return ret;
}

extern void *realloc2xarr(void *orig_arr, size_t *cnt, size_t esiz) {
   size_t new_cnt;
   void *ret;

   // TODO: overflow check; see realloc (3)
   new_cnt = (*cnt) * 2;

   if (orig_arr == NULL) {
      if (*cnt == 0 || esiz == 0) {
         return NULL;
      }
      return malloc(new_cnt * esiz);
   }

   /* orig_arr != NULL */

   if (*cnt == 0 || esiz == 0) {
      free(orig_arr);
      return NULL;
   }

   /* both cnt and esiz are not 0 */
   if ((ret = realloc(orig_arr, new_cnt * esiz)) == NULL) {
      return NULL;
   }

   return ret;
}

/***********
 * stdio.h *
 ***********/
extern FILE *safe_fopen(const char *filename, const char *mode) {
   FILE *fp = fopen(filename, mode);
   if (!fp) vfatal("unable to open the file: %s", filename);
   return fp;
}

extern void safe_fclose(FILE *fp) {
   if (fclose(fp) != EOF)
      return;
   fatal("unable to close a stream");
}

extern void safe_remove(const char *filename) {
   if (!remove(filename))
      return;
   vfatal("unable to remove the file: %s", filename);
}

extern void safe_rename(const char *old, const char *new) {
   if (!rename(old, new))
      return;
   vfatal("unable to rename %s to %s", old, new);
}

extern int safe_fgetc(FILE *fp) {
   int c = fgetc(fp);
   if (c == EOF && ferror(fp))
      fatal("fgetc error");
   return c;
}

extern void safe_fputc(FILE *stream, char ch) {
   if (fputc(ch, stream) == EOF)
      fatal("fputc error");
}

extern void safe_fputs(FILE *stream, const char *line) {
   if (fputs(line, stream) == EOF)
      fatal("fputs error");
}

extern void safe_vfprintf(FILE *stream, const char *format, ...) {
   va_list ap;
   int ret;

   va_start(ap, format);
   ret = vfprintf(stream, format, ap);
   if (ret < 0) exit(EXIT_FAILURE);
   va_end(ap);
}

extern void safe_vprintf(const char *format, ...) {
   va_list ap;
   int ret;

   va_start(ap, format);
   ret = vprintf(format, ap);
   if (ret < 0) exit(EXIT_FAILURE);
   va_end(ap);
}

extern void safe_vprintf2(const char *format, va_list ap) {
   int ret;

   ret = vprintf(format, ap);
   if (ret < 0) {
      exit(EXIT_FAILURE);
   }
}

extern void safe_fwrite(
   void *src,
   size_t siz,
   unsigned int cnt,
   FILE *dest
) {
   https://en.cppreference.com/c/io/fwrite

   if (siz == 0 || cnt == 0) {
      return;  /* in this case, fwrite returns 0 */
   }
   if (fwrite(src, siz, cnt, dest) < cnt) {
      fatal("fwrite error");
   }
}

extern void safe_fseek(FILE *fp, long offset, int whence) {
   if (fseek(fp, offset, whence))
      fatal("fseek error");
}

extern void safe_fgetpos(FILE *fp, fpos_t *pos) {
   if (fgetpos(fp, pos))
      fatal("fgetpos error");
}

extern void safe_fsetpos(FILE *fp, fpos_t *pos) {
   if (fsetpos(fp, pos))
      fatal("fsetpos error");
}

extern void safe_fprintf(FILE *fp, const char *fmt, ...) {
   va_list ap;
   int ret;  /* vfprintf returns int */

   va_start(ap, fmt);
   ret = vfprintf(fp, fmt, ap);
   if (ret < 0)
      fatal("vfprintf error");
   va_end(ap);
}

extern void safe_fscanf(FILE *fp, const char *fmt, int n, ...) {
   va_list ap;
   int ret;  /* vfscanf returns int */

   va_start(ap, n);
   ret = vfscanf(fp, fmt, ap);
   if (ret != n)
      fatal("vfscanf error");
   va_end(ap);
}

extern bool vfprintf_safe(FILE *fp, const char *fmt, va_list ap) {
   int nchar;

   nchar = vfprintf(fp, fmt, ap);
   if (nchar < 0) {
      goto err;
   }

   return true;

err:
   return false;
}

extern bool fprintf_safe(FILE *fp, const char *fmt, ...) {
   bool stat = false;

   va_list ap;

   va_start(ap, fmt);

   if (!vfprintf_safe(fp, fmt, ap)) {
      goto cleanup;
   }

   stat = true;

cleanup:
   va_end(ap);

   if (!stat) {
      goto err;
   }

   return true;

err:
   return false;
}

extern bool log(const char *fmt, ...) {
   bool stat = false;

   va_list ap;

   va_start(ap, fmt);

   if (!vfprintf_safe(stdout, fmt, ap)) {
      goto cleanup;
   }

   stat = true;

cleanup:
   va_end(ap);

   if (!stat) {
      goto err;
   }

   return true;

err:
   return false;
}

extern bool fwrite_safe(
   void *src,
   size_t siz,
   size_t nmemb,
   FILE *dest
) {
   // https://en.cppreference.com/c/io/fwrite

   if (siz == 0 || nmemb == 0) {
      goto ok;  // in this case, fwrite returns 0
   }

   if (nmemb != fwrite(src, siz, nmemb, dest)) {
      goto err;
   }

ok:
   return true;

err:
   return false;
}

extern bool fread_safe(
   void *dest,
   size_t siz,
   size_t nmemb,
   FILE *src
) {
   if (fread(dest, siz, nmemb, src) != nmemb) {
      goto err;
   }

   return true;

err:
   return false;
}

extern FILE *fopen_wrap(
   const char *filename,
   const char *mode,
   bool *fopened
) {
   FILE *fp;

   if (!(fp = fopen(filename, mode))) {
      goto err;
   }

   if (fopened) *fopened = true;
   return fp;

err:
   if (fopened) *fopened = false;
   return NULL;
}

extern bool fclose_wrap(FILE *fp) {
   if (fclose(fp) == EOF) {
      goto err;
   }

   return true;

err:
   return false;
}
