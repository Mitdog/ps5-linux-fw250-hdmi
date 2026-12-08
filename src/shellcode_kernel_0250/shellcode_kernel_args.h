// This file is shared between main payload and kernel shellcode
#ifndef SHELLCODE_KERNEL_ARGS_H
#define SHELLCODE_KERNEL_ARGS_H

#include <stdint.h>

typedef struct {
  uint16_t fw_version;
  uint64_t ktext;
  uint64_t dmap_base;
  uint64_t fun_smp_rendezvous;
  uint64_t fun_smp_no_rendevous_barrier;
  uint64_t g_vbios;
  uint64_t linux_info_va;
  uint64_t hv_entry_cave_pa;
  /* v8: physical pages resolved before Rest Mode; no wake-time user pmap */
  uint64_t linux_info_pa;
  uint64_t bz_page_table_pa;
  uint64_t initrd_page_table_pa;
  uint64_t marker_va;
  uint32_t bz_page_count;
  uint32_t initrd_page_count;
  uint64_t bz_sample_hash;
  uint64_t initrd_sample_hash;
} shellcode_kernel_args;

extern shellcode_kernel_args args; // Declared on main.c

#endif
