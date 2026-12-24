/* CBMC builtin declarations for clangd/LSP (not definitions). */
#ifndef DWMBLOCKS_FAST_PROOFS_CBMC_CPROVER_STUBS_H
#define DWMBLOCKS_FAST_PROOFS_CBMC_CPROVER_STUBS_H

void __CPROVER_assert(_Bool condition, const char *description);
void __CPROVER_assume(_Bool condition);
void __CPROVER_havoc_object(void *p);
void __CPROVER_array_replace(void *dst, const void *src);

#endif
