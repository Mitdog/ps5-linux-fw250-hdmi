#include "main.h"
#include "boot_linux.h"
#include "../include/config_0250.h"
#include "utils.h"

shellcode_kernel_args args = {0};
void (*smp_rendezvous)(void (*)(void *),void (*)(void *),void (*)(void *),void *);
void (*smp_no_rendevous_barrier)(void *);

static int canonical_kernel_pointer(uint64_t p){return (p>>48)==0xFFFF;}

static uint64_t hash_page_starts(uint64_t table_pa, uint32_t count) {
  uint64_t h=14695981039346656037ULL;
  uint32_t list_pages=(uint32_t)((count+FW250_LIST_ENTRIES-1)/FW250_LIST_ENTRIES);
  if(!count || list_pages>FW250_MAX_LIST_PAGES) return 0;
  const volatile uint64_t *dir=(const volatile uint64_t *)(args.dmap_base+table_pa);
  for(uint32_t lp=0;lp<list_pages;lp++) {
    uint64_t list_pa=dir[lp];
    if(!list_pa || (list_pa&(PAGE_SIZE-1)) || list_pa >= (1ULL<<40)) return 0;
    const volatile uint64_t *list=(const volatile uint64_t *)(args.dmap_base+list_pa);
    uint32_t first=(uint32_t)(lp*FW250_LIST_ENTRIES);
    uint32_t last=first+(uint32_t)FW250_LIST_ENTRIES;
    if(last>count)last=count;
    for(uint32_t i=first;i<last;i++) {
      uint64_t pa=list[i-first];
      if(!pa || (pa&(PAGE_SIZE-1)) || pa >= (1ULL<<40)) return 0;
      const volatile uint8_t *sample=(const volatile uint8_t *)(args.dmap_base+pa);
      for(unsigned j=0;j<4;j++) {
        h ^= sample[j];
        h *= 1099511628211ULL;
      }
    }
  }
  return h;
}

__attribute__((section(".entry_point"))) uint32_t main(uint64_t td,uint64_t uap) {
  (void)td;
  volatile shellcode_kernel_args *a=(volatile shellcode_kernel_args *)0x11AA11AA11AA11AAULL;
  __asm__ volatile("" : "+r"(a));
  if(a->fw_version!=0x0250 ||
      !canonical_kernel_pointer(a->ktext) ||
      !canonical_kernel_pointer(a->dmap_base) ||
      !canonical_kernel_pointer(a->marker_va) ||
      !a->bz_page_table_pa || !a->initrd_page_table_pa ||
      !a->bz_page_count || !a->initrd_page_count ||
      a->bz_page_count>FW250_MAX_FILE_PAGES || a->initrd_page_count>FW250_MAX_FILE_PAGES ||
      ((a->bz_page_table_pa|a->initrd_page_table_pa)&(PAGE_SIZE-1))) return 0x2901;
  init_global_pointers(a);
  volatile uint8_t *m=(volatile uint8_t*)args.marker_va;
  m[1]=0x5A;
  if(uap!=0x2500C0DEULL){m[2]=0xE1;return 0x2902;}
  m[2]=0xC3;
  uint64_t bh=hash_page_starts(args.bz_page_table_pa,args.bz_page_count);
  if(!bh || bh!=args.bz_sample_hash) {m[3]=0xE2;return 0x2903;}
  m[3]=0xD4;
  uint64_t ih=hash_page_starts(args.initrd_page_table_pa,args.initrd_page_count);
  if(!ih || ih!=args.initrd_sample_hash){m[4]=0xE3;return 0x2904;}
  m[4]=0xE5;

  /* Cr0wTom Rest v1.0: V9 previously returned here (diagnostic-only).
   * The next three operations are the original firmware-2.50 Linux path,
   * relocated into V9's wake-time kernel text and physical image-list context.
   * This is experimental: success of post-resume HV state is NOT established.
   */
  m[5]=0xA0;   /* full Linux preparation entered */
  int result=prepare_linux_0250();
  if(result){m[5]=0xE1;return (uint32_t)result;}
  m[5]=0xF1;   /* copied Linux images and prepared L0 code */

  result=install_hv_entry_0250();
  if(result){m[6]=0xE2;return (uint32_t)result;}
  m[6]=0xF2;   /* gateway installed; ready for full SMP/hypervisor handoff */

  result=final_handoff_0250();
  m[6]=0xE3;   /* only if the full handoff returned */
  return (uint32_t)result;
}
