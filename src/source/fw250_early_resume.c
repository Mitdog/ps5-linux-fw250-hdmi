#include "fw250_early_resume.h"
#include "../shellcode_kernel_0250/shellcode_kernel_args.h"
#include "config_0250.h"
#include "staging_0250.h"
#include "utils.h"
extern unsigned char shellcode_kernel_0250_bin[];
extern unsigned int shellcode_kernel_0250_bin_len;
#include <stdint.h>
#include <string.h>
#include <stdio.h>

#define HOOK_OFF 0x3736D2ULL
#define TRAMP_OFF 0x500ULL
static const uint8_t original[5] = {0xe8,0x39,0x2e,0x2b,0x00};
static const uint8_t patched[5] = {0xe8,0x29,0xce,0xc8,0xff};
static uint64_t marker_va;
uint64_t fw250_marker_address(void) { return marker_va; }
/* v8: reuse original 2.50 full-handoff trampoline, with the v7-proven
   ACPI hook and stage-cave installation. The marker page records progress. */
static const uint8_t full_trampoline_template[] = {
  0x41,0x53,0x49,0xbb,0,0,0,0,0,0,0,0,0x41,0xc6,0x03,0xa5,0x41,0x5b,
  0x41,0x53,0xe8,0x09,0x60,0x62,0x00,0x41,0x5b,
  0x9c,0x50,0x51,0x52,0x57,0x56,0x41,0x50,0x41,0x51,0x41,0x52,0x41,0x53,
  0x48,0x83,0xec,0x08,0x31,0xff,
  0x48,0xbe,0xde,0xc0,0x00,0x25,0x00,0x00,0x00,0x00,
  0xe8,0xd4,0xfa,0x04,0x00,
  0x48,0x83,0xc4,0x08,0x41,0x5b,0x41,0x5a,0x41,0x59,0x41,0x58,
  0x5e,0x5f,0x5a,0x59,0x58,0x9d,0xc3
};
_Static_assert(sizeof(full_trampoline_template)==81,"full trampoline size changed");
static void patch_rel32(uint8_t *instruction,uint64_t source,uint64_t target) {
  int64_t displacement=(int64_t)target-(int64_t)(source+5);
  int32_t rel=(int32_t)displacement;
  memcpy(instruction+1,&rel,4);
}
_Static_assert(sizeof(shellcode_kernel_args)==120,"full-boot args ABI changed");
#define FW250_TABLE_CAPACITY (PAGE_SIZE / sizeof(uint64_t))
static uint64_t page_table_buffer[FW250_TABLE_CAPACITY];
static uint64_t page_table_verify[FW250_TABLE_CAPACITY];
static int store_source_page_table(uint64_t source_va, uint64_t file_size,
                                   uint64_t *table_pa_out,
                                   uint32_t *count_out, uint64_t *hash_out) {
  if (!file_size || file_size > (uint64_t)FW250_TABLE_CAPACITY*PAGE_SIZE)
    return -1;
  uint32_t count = (uint32_t)((file_size + PAGE_SIZE - 1)/PAGE_SIZE);
  const uint64_t dest_lo=cave_bzImage;
  const uint64_t dest_hi=cave_bzImage+
      ALIGN_UP(linux_i.bzimage_size,PAGE_SIZE)+
      ALIGN_UP(linux_i.initrd_size,PAGE_SIZE);
  if(dest_hi<=dest_lo || dest_hi>hv_stack_floor)return -1;
  uint64_t table_pa = staging_0250_alloc_page();
  if (!table_pa || (table_pa & (PAGE_SIZE-1)) || table_pa >= (1ULL<<40) ||
      (table_pa<dest_hi && table_pa+PAGE_SIZE>dest_lo))
    return -1;
  memset(page_table_buffer,0,sizeof(page_table_buffer));
  uint64_t h=14695981039346656037ULL;
  for (uint32_t i=0;i<count;i++) {
    uint64_t phys=staging_0250_user_pa(source_va+(uint64_t)i*PAGE_SIZE);
    if (!phys || (phys&(PAGE_SIZE-1)) || phys >= (1ULL<<40) ||
        (phys<dest_hi && phys+PAGE_SIZE>dest_lo))
      return -1;
    page_table_buffer[i]=phys;
    /* Sample first four bytes of every source page through the same PA
       the wake stage will use. Hash bytes in a defined little-endian order. */
    uint32_t sample=0;
    if (kernel_copyout(dmap+phys,&sample,sizeof(sample))) return -1;
    for(unsigned b=0;b<4;b++) {
      h^=(uint8_t)(sample>>(8*b));
      h*=1099511628211ULL;
    }
    if ((i&255U)==0) {
      printf("[FW250-V8] source-pages %u/%u\n",i,count); fflush(stdout);
    }
  }
  /* Copy/verify in small bounded chunks; the PS5 kernel copy helpers have
     not been shown reliable for arbitrarily large single transfers. */
  for (size_t off=0;off<(size_t)count*sizeof(uint64_t);off+=256) {
    size_t n=(size_t)count*sizeof(uint64_t)-off;
    if(n>256)n=256;
    if(kernel_copyin((uint8_t*)page_table_buffer+off,dmap+table_pa+off,n) ||
       kernel_copyout(dmap+table_pa+off,(uint8_t*)page_table_verify+off,n) ||
       memcmp((uint8_t*)page_table_buffer+off,(uint8_t*)page_table_verify+off,n))
      return -1;
  }
  /* Check first and last source pages via direct map before we install hook. */
  uint32_t first_private=0,first_dmap=0,last_private=0,last_dmap=0;
  uint64_t last_va=source_va+((uint64_t)count-1)*PAGE_SIZE;
  if(kernel_copyout(source_va,&first_private,4) ||
     kernel_copyout(dmap+page_table_buffer[0],&first_dmap,4) ||
     kernel_copyout(last_va,&last_private,4) ||
     kernel_copyout(dmap+page_table_buffer[count-1],&last_dmap,4) ||
     first_private!=first_dmap || last_private!=last_dmap) return -1;
  *table_pa_out=table_pa;
  *count_out=count;
  *hash_out=h;
  return 0;
}
static int prepare_wake_phys_sources(shellcode_kernel_args *wa) {
  wa->linux_info_pa=staging_0250_user_pa(linux_i.linux_info);
  if (!wa->linux_info_pa || (wa->linux_info_pa&(PAGE_SIZE-1)) ||
      wa->linux_info_pa >= (1ULL<<40)) return -1;
  uint64_t dest_lo=cave_bzImage;
  uint64_t dest_hi=cave_bzImage+
      ALIGN_UP(linux_i.bzimage_size,PAGE_SIZE)+
      ALIGN_UP(linux_i.initrd_size,PAGE_SIZE);
  if (dest_hi<=dest_lo || dest_hi>hv_stack_floor ||
      (wa->linux_info_pa<dest_hi && wa->linux_info_pa+PAGE_SIZE>dest_lo) ||
      ((marker_va-dmap)<dest_hi && (marker_va-dmap)+PAGE_SIZE>dest_lo))
    return -1;
  struct linux_info verify={0};
  if(kernel_copyout(dmap+wa->linux_info_pa,&verify,sizeof(verify)) ||
     memcmp(&verify,&linux_i,sizeof(verify))) return -1;
  if(linux_i.bzimage!=kernel_cave_bzImage ||
     linux_i.initrd!=kernel_cave_bzImage+ALIGN_UP(linux_i.bzimage_size,PAGE_SIZE))
    return -1;
  printf("[FW250-V8] building bzImage physical page list\n"); fflush(stdout);
  if(store_source_page_table(linux_i.bzimage,linux_i.bzimage_size,
         &wa->bz_page_table_pa,&wa->bz_page_count,
         &wa->bz_sample_hash)) return -1;
  printf("[FW250-V8] building initrd physical page list\n"); fflush(stdout);
  if(store_source_page_table(linux_i.initrd,linux_i.initrd_size,
         &wa->initrd_page_table_pa,&wa->initrd_page_count,
         &wa->initrd_sample_hash)) return -1;
  uint32_t hdrs=0;
  uint64_t head_pa=staging_0250_user_pa(linux_i.bzimage+0x202ULL);
  if(!head_pa || kernel_copyout(dmap+head_pa,&hdrs,4) || hdrs!=0x53726448U)
    return -1;
  wa->marker_va=marker_va;
  return 0;
}
static uint8_t stage_copy[0x4000];
static uint8_t verify_copy[0x4000];

int fw250_early_resume_install(void) {
  printf("[FW250-INSTALL] 01 entered installer\n"); fflush(stdout);

  if (!shellcode_kernel_0250_bin_len || shellcode_kernel_0250_bin_len > 0x4000)
    return -1;
  // Runtime check: avoid writing into a non-pristine console kernel page.
  uint64_t dst = ktext + FW250_RESUME_STAGE_OFF;
  // Check each 4-KiB page separately: large cross-page kernel copies are
  // not established as reliable in the current early-resume environment.
  for (size_t off = 0; off < sizeof(verify_copy); off += 0x1000) {
    printf("[FW250-INSTALL] 02 read dst off=0x%zx len=0x1000\n", off);
    fflush(stdout);
    if (kernel_copyout(dst + off, verify_copy + off, 0x1000)) {
      printf("[FW250-INSTALL] FAIL 02 read dst off=0x%zx\n", off);
      fflush(stdout);
      return -2;
    }
  }
  printf("[FW250-INSTALL] 03 checking destination bytes\n"); fflush(stdout);
  for (unsigned i=0;i<0x4000;i++) if (verify_copy[i] != 0xCC) return -3;
  printf("[FW250-INSTALL] 04 checking hook and trampoline\n"); fflush(stdout);
  uint8_t before[5] = {0}, unused[0x100] = {0};
  if (kernel_copyout(ktext+HOOK_OFF, before,5) || memcmp(before,original,5) ||
      kernel_copyout(ktext+TRAMP_OFF,unused,sizeof(unused))) return -4;
  for (unsigned i=0;i<sizeof(unused);i++) if (unused[i]!=0xCC) return -5;
  /* Allocate a fresh 16-KiB RW page used only as a diagnostic marker.
     Avoid wake-time writing to protected kernel *code* memory. */
  uint64_t marker_pa = staging_0250_alloc_page();
  if (!marker_pa || (marker_pa & 0x3FFF) || marker_pa >= (1ULL<<40))
    return -10;
  marker_va = dmap + marker_pa;
  uint8_t probe[7] = {0xff,0xff,0xff,0xff,0xff,0xff,0xff};
  const uint8_t pattern[7] = {0x5A, 0xA5, 0xC3, 0xD4, 0xE5, 0xF6, 0x77}, zero[7] = {0,0,0,0,0,0,0};
  if (kernel_copyin(zero, marker_va, sizeof(zero)) ||
      kernel_copyout(marker_va, probe, sizeof(probe)) ||
      memcmp(probe,zero,sizeof(probe)) ||
      kernel_copyin(pattern, marker_va, sizeof(pattern)) ||
      kernel_copyout(marker_va, probe, sizeof(probe)) ||
      memcmp(probe,pattern,sizeof(probe)) ||
      kernel_copyin(zero, marker_va, sizeof(zero)) ||
      kernel_copyout(marker_va, probe, sizeof(probe)) ||
      memcmp(probe,zero,sizeof(probe)))
    return -10;
  printf("[FW250-MARKER] ARMED: writable DRAM page verified\n");
  fflush(stdout);
  // Copy the ALREADY RELOCATED stage with its runtime args pointer, not the raw blob.
  printf("[FW250-INSTALL] 05 reading prepared kernel stage\n"); fflush(stdout);
  for (size_t off = 0; off < shellcode_kernel_0250_bin_len; off += 0x1000) {
    size_t len = shellcode_kernel_0250_bin_len - off;
    if (len > 0x1000) len = 0x1000;

    printf("[FW250-INSTALL] 05a read staged source off=0x%zx len=0x%zx\n", off, len);
    fflush(stdout);
    if (kernel_copyout(kernel_cave_shellcode + off, stage_copy + off, len)) {
      printf("[FW250-INSTALL] FAIL 05a source off=0x%zx\n", off);
      fflush(stdout);
      return -6;
    }

    printf("[FW250-INSTALL] 05b write kernel dst off=0x%zx len=0x%zx\n", off, len);
    fflush(stdout);
    if (kernel_copyin(stage_copy + off, dst + off, len)) {
      printf("[FW250-INSTALL] FAIL 05b write off=0x%zx\n", off);
      fflush(stdout);
      return -6;
    }

    printf("[FW250-INSTALL] 05c verify kernel dst off=0x%zx len=0x%zx\n", off, len);
    fflush(stdout);
    if (kernel_copyout(dst + off, verify_copy + off, len) ||
        memcmp(stage_copy + off, verify_copy + off, len)) {
      printf("[FW250-INSTALL] FAIL 05c verify off=0x%zx\n", off);
      fflush(stdout);
      return -6;
    }
  }
  /* v8 source tables: physical page arrays, each within one 16 KiB page.
     These source aliases are checked BEFORE sleep, never via loader-pmap on wake. */
  printf("[FW250-INSTALL] 05d preparing direct-map page lists\n"); fflush(stdout);
  if (shellcode_kernel_0250_bin_len > FW250_STAGED_ARGS_OFF ||
      FW250_STAGED_ARGS_OFF + sizeof(shellcode_kernel_args) > 0x4000)
    return -9;
  shellcode_kernel_args wake_args={0}, check_args={0};
  if (fw250_get_staged_args_0250(&wake_args,sizeof(wake_args)) ||
      prepare_wake_phys_sources(&wake_args)) {
    printf("[FW250-V8] ERROR: physical page tables / metadata preflight\n");
    fflush(stdout);
    return -12;
  }
  if (kernel_copyin(&wake_args,dst+FW250_STAGED_ARGS_OFF,sizeof(wake_args)) ||
      kernel_copyout(dst+FW250_STAGED_ARGS_OFF,&check_args,sizeof(check_args)) ||
      memcmp(&wake_args,&check_args,sizeof(wake_args))) return -9;
  printf("[FW250-V8] page lists READY: bz=%u initrd=%u\n",
         wake_args.bz_page_count,wake_args.initrd_page_count);
  fflush(stdout);
  /* The original 63-byte full-handoff call sequence. It invokes Sony's
     original function first, then passes the 0x2500C0DE sentinel to stage. */
  printf("[FW250-INSTALL] 06 full Linux trampoline (no stage stub)\n");
  fflush(stdout);
  uint8_t trampoline[sizeof(full_trampoline_template)];
  memcpy(trampoline,full_trampoline_template,sizeof(trampoline));
  memcpy(trampoline+4,&marker_va,sizeof(marker_va));
  patch_rel32(trampoline+20,ktext+TRAMP_OFF+20,ktext+0x626510ULL);
  patch_rel32(trampoline+57,ktext+TRAMP_OFF+57,dst);
  if (kernel_copyin(trampoline,ktext+TRAMP_OFF,sizeof(trampoline)) ||
      kernel_copyout(ktext+TRAMP_OFF,unused,sizeof(trampoline)) ||
      memcmp(unused,trampoline,sizeof(trampoline))) return -7;
  printf("[FW250-INSTALL] 07 installing ACPI redirect\n"); fflush(stdout);
  if (kernel_copyin(patched,ktext+HOOK_OFF,5) ||
      kernel_copyout(ktext+HOOK_OFF,before,5) ||
      memcmp(before,patched,5)) return -8;
  printf("[FW250-V8] INSTALL COMPLETE, full Linux handoff ENABLED\n"); fflush(stdout);
  return 0;
}

int fw250_early_resume_restore(void) {
  uint8_t current[5]={0};
  if (kernel_copyout(ktext+HOOK_OFF,current,5)) return -1;
  if (memcmp(current,patched,5)) return -2;
  if (kernel_copyin(original,ktext+HOOK_OFF,5) ||
      kernel_copyout(ktext+HOOK_OFF,current,5) ||
      memcmp(current,original,5)) return -3;
  return 0;
}
