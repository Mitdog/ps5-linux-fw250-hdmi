#include "boot_linux.h"
#include "../include/config_0250.h"
#include "../include/linux.h"
#include "../shellcode_hv_0250/shellcode_hv_0250.h"
#include "main.h"
#include "utils.h"
#include <stdint.h>

#define HV_JUMP_TABLE 0x245BEE0ULL
#define HV_JUMP_TABLE_HYPERCALL_4 0x70ULL
#define HV_JUMP_TABLE_ORIGINAL_4 0xFE684824U
#define HV_CODE_BUDGET 0x2000ULL
#define VBIOS_DEST_PA 0xC0000ULL
#define VBIOS_SIZE 0x10000ULL
#define UART_TX_PA 0xC1010104ULL
#define HV_ENTRY_DMAP_TX_A 3
#define HV_ENTRY_DMAP_TX_B 26
#define KERNEL_HANDOFF_CAVE_OFFSET (kernel_hv_entry_cave_offset + 0x100ULL)
#define KERNEL_HANDOFF_BUDGET 0x100ULL
#define HANDOFF_AUDIT_MARKER 0x1122334455667788ULL
#define HANDOFF_ENTRY_MARKER 0x8877665544332211ULL
#define ALIGN_UP(value, alignment)                                             \
  (((value) + (alignment) - 1) & ~((alignment) - 1))

extern const uint8_t handoff_template_start[]
    __attribute__((visibility("hidden")));
extern const uint8_t handoff_template_end[]
    __attribute__((visibility("hidden")));

__asm__(".pushsection .text.handoff_template,\"ax\",@progbits\n"
        ".global handoff_template_start\n"
        ".hidden handoff_template_start\n"
        "handoff_template_start:\n"
        "movabs $0x1122334455667788, %r12\n"
        "movabs $0x8877665544332211, %r13\n"
        "mov $1, %eax\n"
        "cpuid\n"
        "shr $24, %ebx\n"
        "and $0xff, %ebx\n"
        "mov $1, %ebp\n"
        "mov %ebx, %ecx\n"
        "shl %cl, %ebp\n"
        "lock or %ebp, 0(%r12)\n"
        "1:\n"
        "clflush 0(%r13)\n"
        "mfence\n"
        "cmpl $0xfdbe8120, 0(%r13)\n"
        "jne 2f\n"
        "lock or %ebp, 4(%r12)\n"
        "2:\n"
        "mov $4, %eax\n"
        "vmmcall\n"
        "lock or %ebp, 8(%r12)\n"
        "pause\n"
        "jmp 1b\n"
        ".global handoff_template_end\n"
        ".hidden handoff_template_end\n"
        "handoff_template_end:\n"
        ".popsection\n");

static struct linux_info info;

_Static_assert(cave_hv_paging == 0x100000000ULL,
               "L0 identity CR3 changed");
_Static_assert(cave_hv_code == 0x100008000ULL,
               "L0 shellcode address changed");
_Static_assert(cave_hv_audit + 0x1000ULL == cave_hv_code,
               "handoff audit page layout changed");
_Static_assert((uint32_t)(kernel_hv_entry_cave_offset - HV_JUMP_TABLE) ==
                   0xFDBE8120U,
               "global handoff dispatch target changed");
_Static_assert(cave_hv_code + HV_CODE_BUDGET <= cave_linux_info,
               "L0 shellcode overlaps Linux metadata");

static const uint8_t hv_entry_stub_template[] = {
    0xFA,                                     /* cli */
    0x48, 0xB8, 0, 0, 0, 0, 0, 0, 0, 0,   /* movabs dmap UART TX, %rax */
    0xC7, 0x00, 'A', 0, 0, 0,                /* dispatch reached */
    0x0F, 0x01, 0x15, 0x39, 0, 0, 0,       /* lgdt 0x39(%rip) */
    0x48, 0xB8, 0, 0, 0, 0, 0, 0, 0, 0,   /* movabs dmap UART TX, %rax */
    0xC7, 0x00, 'B', 0, 0, 0,                /* GDT loaded */
    0x48, 0xB8,                               /* movabs $0x100000000, %rax */
    0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
    0x0F, 0x22, 0xD8,                         /* mov %rax, %cr3 */
    0x48, 0xB8, 0x04, 0x01, 0x01, 0xC1,     /* movabs physical UART TX, %rax */
    0x00, 0x00, 0x00, 0x00,
    0xC7, 0x00, 'C', 0, 0, 0,                /* identity CR3 active */
    0x48, 0xB8, 0x00, 0x80, 0x00, 0x00,     /* movabs L0 RIP, %rax */
    0x01, 0x00, 0x00, 0x00,
    0xFF, 0xE0,                               /* jmp *%rax */
    0x27, 0x00,                               /* GDT limit */
    0x00, 0x60, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, /* GDT base */
};
_Static_assert(sizeof(hv_entry_stub_template) == 91,
               "traced L0 entry stub changed");

static const uint64_t l0_gdt[] = {
    0,
    0,
    0x00AF9A000000FFFFULL,
    0x00CF92000000FFFFULL,
    0x00AF9A000000FFFFULL,
};

static int add_overflows(uint64_t start, uint64_t size, uint64_t limit) {
  return size > limit || start > limit - size;
}

static int replace_unique_qword(uint8_t *data, uint64_t len, uint64_t marker,
                                uint64_t replacement) {
  uint32_t matches = 0;
  for (uint64_t i = 0; i + sizeof(marker) <= len; i++) {
    uint64_t value;
    copy_bytes(&value, data + i, sizeof(value));
    if (value == marker) {
      copy_bytes(data + i, &replacement, sizeof(replacement));
      matches++;
    }
  }
  return matches == 1 ? 0 : -1;
}

static int install_hv_code(void) {
  if (shellcode_hv_0250_bin_len == 0 ||
      shellcode_hv_0250_bin_len > HV_CODE_BUDGET)
    return -0x2510;

  uint64_t *pml4 = (uint64_t *)phys_to_dmap(cave_hv_paging);
  uint64_t *identity_pdpt =
      (uint64_t *)phys_to_dmap(cave_hv_identity_pdpt);
  uint64_t *transition_pdpt =
      (uint64_t *)phys_to_dmap(cave_hv_transition_pdpt);
  uint64_t *transition_pd =
      (uint64_t *)phys_to_dmap(cave_hv_transition_pd);
  uint64_t *transition_pt =
      (uint64_t *)phys_to_dmap(cave_hv_transition_pt);
  uint64_t transition_va = args.ktext + kernel_hv_entry_cave_offset;
  uint64_t pml4_index = (transition_va >> 39) & 0x1FF;
  uint64_t pdpt_index = (transition_va >> 30) & 0x1FF;
  uint64_t pd_index = (transition_va >> 21) & 0x1FF;
  uint64_t pt_index = (transition_va >> 12) & 0x1FF;
  const uint64_t entries[] = {
      0x0000000000000083ULL,
      0x0000000040000083ULL,
      0x0000000080000083ULL,
      0x00000000C0000083ULL,
      0x0000000100000083ULL,
  };

  if (pml4_index == 0 || !args.hv_entry_cave_pa ||
      (args.hv_entry_cave_pa & 0xFFF))
    return -0x2511;

  zero_bytes(pml4, 0x5000);
  pml4[0] = cave_hv_identity_pdpt + 3;
  for (uint32_t i = 0; i < sizeof(entries) / sizeof(entries[0]); i++)
    identity_pdpt[i] = entries[i];
  pml4[pml4_index] = cave_hv_transition_pdpt + 3;
  transition_pdpt[pdpt_index] = cave_hv_transition_pd + 3;
  transition_pd[pd_index] = cave_hv_transition_pt + 3;
  transition_pt[pt_index] = args.hv_entry_cave_pa + 3;
  if (pml4[0] != cave_hv_identity_pdpt + 3 ||
      !bytes_equal(identity_pdpt, entries, sizeof(entries)) ||
      pml4[pml4_index] != cave_hv_transition_pdpt + 3 ||
      transition_pdpt[pdpt_index] != cave_hv_transition_pd + 3 ||
      transition_pd[pd_index] != cave_hv_transition_pt + 3 ||
      transition_pt[pt_index] != args.hv_entry_cave_pa + 3)
    return -0x2512;

  void *gdt = (void *)phys_to_dmap(cave_hv_gdt);
  zero_bytes(gdt, 0x1000);
  copy_bytes(gdt, l0_gdt, sizeof(l0_gdt));
  if (!bytes_equal(gdt, l0_gdt, sizeof(l0_gdt)))
    return -0x2513;

  void *audit = (void *)phys_to_dmap(cave_hv_audit);
  zero_bytes(audit, 0x1000);
  for (uint32_t i = 0; i < 3; i++) {
    if (((volatile uint32_t *)audit)[i] != 0)
      return -0x2515;
  }

  void *destination = (void *)phys_to_dmap(cave_hv_code);
  zero_bytes(destination, HV_CODE_BUDGET);
  copy_bytes(destination, shellcode_hv_0250_bin,
             shellcode_hv_0250_bin_len);
  if (!bytes_equal(destination, shellcode_hv_0250_bin,
                   shellcode_hv_0250_bin_len))
    return -0x2514;
  return 0;
}

/* v8: source pages are physically noncontiguous. Never treat a single
   direct-map alias as a linear 13/27MB source buffer. The page lists were
   resolved and verified before Rest Mode. */
static int copy_pages_dmap(uint64_t dest_pa, uint64_t list_pa,
                           uint64_t total_size, uint32_t page_count,
                           uint32_t unused_tag) {
  (void)unused_tag;
  if (!list_pa || (list_pa & (PAGE_SIZE-1)) ||
      page_count > PAGE_SIZE/sizeof(uint64_t) || !page_count ||
      page_count != (total_size+PAGE_SIZE-1)/PAGE_SIZE)
    return -1;
  const volatile uint64_t *list=(const volatile uint64_t*)phys_to_dmap(list_pa);
  uint64_t copied=0;
  for (uint32_t i=0;i<page_count;i++) {
    uint64_t pa=list[i];
    if (!pa || (pa&(PAGE_SIZE-1)) || pa >= (1ULL<<40)) return -1;
    uint64_t n=total_size-copied;
    if (n>PAGE_SIZE)n=PAGE_SIZE;
    const void *src=(const void*)phys_to_dmap(pa);
    void *dst=(void*)phys_to_dmap(dest_pa+copied);
    copy_bytes(dst,src,n);
    if (!bytes_equal(dst,src,n)) return -1;
    copied+=n;
  }
  return copied==total_size ? 0 : -1;
}

/* ===== TEST 1 (2a): FW2.50 converter bring-up -- constants only ===== */
/* All values below are measured constants; no display config, no tables. */
#define T1_TX_IMG_OFF           0xAD6770ULL  /* FW2.50 transmitter_control wrapper */
#define T1_MP3_INIT_IMG_OFF     0x90B870ULL  /* FW2.50 mp3_initialize             */
#define T1_MP3_INVOKE_IMG_OFF   0x90A6F0ULL  /* FW2.50 mp3_invoke                 */
#define T1_STATE_SLOT_OFF       0x8264518ULL /* dispatcher state slot (params_global+0x10) */
#define T1_BLOB_OFF             0x8264530ULL /* registered 64 KB GPU VBIOS blob   */
#define T1_MP3_RSP_OFF          0x1000U      /* inside linux_info page (struct ends 0xC38) */
#define T1_MP3_RSP_SIZE         0x1408U      /* FW11 mp3_rsp[1282] ints          */
#define T1_MP3_REQ_OFF          0x2420U      /* inside linux_info page           */
#define T1_MP3_REQ_SIZE         0x1404U      /* FW11 mp3_req[1281] ints          */
#define T1_CMD_DIG1TRANSMITTERCONTROL 0x4c
#define T1_ACTION_ENABLE        1

struct t1_dig_transmitter_control_params_v1_6 {
  uint8_t phyid;
  uint8_t action;
  uint8_t digmode;
  uint8_t lanenum;
  uint32_t symclk_10khz;
  uint8_t hpdsel;
  uint8_t digfe_sel;
  uint8_t connobj_id;
  uint8_t reserved;
  uint32_t reserved1;
};

static void t1_uart_hex32(uint32_t value) {
  static const char hx[16] = {'0','1','2','3','4','5','6','7','8','9',
                              'a','b','c','d','e','f'};
  uart_putc('0');
  uart_putc('x');
  for (int shift = 28; shift >= 0; shift -= 4)
    uart_putc((uint8_t)hx[(value >> shift) & 0xFU]);
  uart_putc('\n');
}

static void test1_converter_bringup(void) {
  activate_uart_0250();
  uart_marker("[T1:START]\n");

  uint8_t params[32];
  for (unsigned i = 0; i < sizeof(params); i++)
    params[i] = 0;
  struct t1_dig_transmitter_control_params_v1_6 *p =
      (struct t1_dig_transmitter_control_params_v1_6 *)params;
  p->phyid = 0;
  p->action = (uint8_t)T1_ACTION_ENABLE;
  p->digmode = 0;
  p->lanenum = 4;
  p->symclk_10khz = 27000U * 30U / 10U; /* 81000 */
  p->hpdsel = 0;
  p->digfe_sel = 0;
  p->connobj_id = 0;
  p->reserved = 0;
  p->reserved1 = 0;

  /* Safety: call tx only if the firmware registered the 64 KB VBIOS blob as
   * the dispatcher state (measured on FW2.50 boot: KT+0x8264530, magic 55 AA). */
  uint64_t state = *(volatile uint64_t *)(args.ktext + T1_STATE_SLOT_OFF);
  uint64_t expect = args.ktext + T1_BLOB_OFF;
  uint8_t m0 = *(volatile uint8_t *)(args.ktext + T1_BLOB_OFF);
  uint8_t m1 = *(volatile uint8_t *)(args.ktext + T1_BLOB_OFF + 1);
  if (state != expect || m0 != 0x55 || m1 != 0xAA) {
    uart_marker("[T1:TX SKIP STATE]\n");
    t1_uart_hex32((uint32_t)(state >> 32));
    t1_uart_hex32((uint32_t)state);
    uart_marker("[T1:DONE]\n");
    return;
  }

  int (*tx)(int, void *) = (int (*)(int, void *))(args.ktext + T1_TX_IMG_OFF);
  int rtx = tx(T1_CMD_DIG1TRANSMITTERCONTROL, params);
  uart_marker("[T1:TX RET]\n");
  t1_uart_hex32((uint32_t)rtx);

  int (*mp3_init)(int) = (int (*)(int))(args.ktext + T1_MP3_INIT_IMG_OFF);
  int (*mp3_invoke)(int, void *, void *) =
      (int (*)(int, void *, void *))(args.ktext + T1_MP3_INVOKE_IMG_OFF);

  uint8_t *li = (uint8_t *)phys_to_dmap(args.linux_info_pa);
  int *rsp = (int *)(li + T1_MP3_RSP_OFF);
  int *req = (int *)(li + T1_MP3_REQ_OFF);

  /* FW11's static mp3_req/mp3_rsp arrays start zeroed; the linux_info page
   * does not, so clear the full FW11-size regions before first use. */
  zero_bytes(rsp, T1_MP3_RSP_SIZE);
  zero_bytes(req, T1_MP3_REQ_SIZE);

  int rinit = mp3_init(0);
  uart_marker("[T1:MP3 INIT RET]\n");
  t1_uart_hex32((uint32_t)rinit);

  req[0] = 0; req[1] = 1;
  int rhdcp = mp3_invoke(21, req, rsp);
  uart_marker("[T1:MP3 21 RET]\n");
  t1_uart_hex32((uint32_t)rhdcp);

  req[0] = 0; req[1] = 1;
  int rout = mp3_invoke(22, req, rsp);
  uart_marker("[T1:MP3 22 RET]\n");
  t1_uart_hex32((uint32_t)rout);

  uart_marker("[T1:DONE]\n");
}

int prepare_linux_0250(void) {
  ((volatile uint8_t*)args.marker_va)[2]=0xC3;
  uart_marker("[K25:PREP START]\n");
  int result=install_hv_code();
  if(result)return result;
  const uint8_t *vbios=(const uint8_t*)args.g_vbios;
  if(vbios[0]!=0x55 || vbios[1]!=0xAA)return -0x2520;
  void *vbios_dest=(void*)phys_to_dmap(VBIOS_DEST_PA);
  copy_bytes(vbios_dest,vbios,VBIOS_SIZE);
  if(!bytes_equal(vbios_dest,vbios,VBIOS_SIZE))return -0x2521;
  test1_converter_bringup();

  copy_bytes(&info,(const void*)phys_to_dmap(args.linux_info_pa),sizeof(info));
  if(!info.bzimage || !info.initrd || info.bzimage_size<0x400 ||
     !info.initrd_size || info.bzimage!=kernel_cave_bzImage ||
     info.initrd!=kernel_cave_bzImage+ALIGN_UP(info.bzimage_size,PAGE_SIZE))
    return -0x2522;
  if (args.bz_page_count!=(info.bzimage_size+PAGE_SIZE-1)/PAGE_SIZE ||
      args.initrd_page_count!=(info.initrd_size+PAGE_SIZE-1)/PAGE_SIZE)
    return -0x2525;

  info.bzimage=cave_bzImage;
  info.initrd=cave_bzImage+ALIGN_UP(info.bzimage_size,PAGE_SIZE);
  info.n_tmrs=0;
  if(info.initrd<info.bzimage ||
     add_overflows(info.bzimage,info.bzimage_size,hv_stack_floor) ||
     add_overflows(info.initrd,info.initrd_size,hv_stack_floor))return -0x2523;

  uart_marker("[K25:COPY BZ START]\n");
  if(copy_pages_dmap(info.bzimage,args.bz_page_table_pa,
       info.bzimage_size,args.bz_page_count,1)) return -0x2526;
  ((volatile uint8_t*)args.marker_va)[3]=0xD4;
  uart_marker("[K25:COPY BZ DONE]\n");
  if(copy_pages_dmap(info.initrd,args.initrd_page_table_pa,
       info.initrd_size,args.initrd_page_count,2))return -0x2527;
  ((volatile uint8_t*)args.marker_va)[4]=0xE5;
  uart_marker("[K25:COPY INITRD DONE]\n");
  void *info_dest=(void*)phys_to_dmap(cave_linux_info);
  copy_bytes(info_dest,&info,sizeof(info));
  if(!bytes_equal(info_dest,&info,sizeof(info)))return -0x2524;
  uart_marker("[K25:PREP DONE]\n");
  return 0;
}

int install_hv_entry_0250(void) {
  volatile uint32_t *entry =
      (volatile uint32_t *)(args.ktext + HV_JUMP_TABLE +
                            HV_JUMP_TABLE_HYPERCALL_4);
  volatile uint8_t *cave_ptr =
      (volatile uint8_t *)(args.ktext + kernel_hv_entry_cave_offset);
  volatile uint8_t *handoff_ptr =
      (volatile uint8_t *)(args.ktext + KERNEL_HANDOFF_CAVE_OFFSET);
  uint64_t handoff_len =
      (uint64_t)(handoff_template_end - handoff_template_start);

  if (*entry != HV_JUMP_TABLE_ORIGINAL_4 || handoff_len == 0 ||
      handoff_len > KERNEL_HANDOFF_BUDGET)
    return -0x2530;
  for (uint32_t i = 0; i < sizeof(hv_entry_stub_template); i++) {
    if (cave_ptr[i] != 0xCC)
      return -0x2531;
  }
  for (uint32_t i = 0; i < handoff_len; i++) {
    if (handoff_ptr[i] != 0xCC)
      return -0x2533;
  }

  uint8_t hv_entry_stub[sizeof(hv_entry_stub_template)];
  copy_bytes(hv_entry_stub, hv_entry_stub_template,
             sizeof(hv_entry_stub_template));
  uint64_t dmap_uart_tx = args.dmap_base + UART_TX_PA;
  copy_bytes(hv_entry_stub + HV_ENTRY_DMAP_TX_A, &dmap_uart_tx,
             sizeof(dmap_uart_tx));
  copy_bytes(hv_entry_stub + HV_ENTRY_DMAP_TX_B, &dmap_uart_tx,
             sizeof(dmap_uart_tx));

  uint8_t handoff[KERNEL_HANDOFF_BUDGET];
  zero_bytes(handoff, sizeof(handoff));
  copy_bytes(handoff, handoff_template_start, handoff_len);
  uint64_t audit_dmap = args.dmap_base + cave_hv_audit;
  uint64_t entry_va = args.ktext + HV_JUMP_TABLE +
                      HV_JUMP_TABLE_HYPERCALL_4;
  if (replace_unique_qword(handoff, handoff_len, HANDOFF_AUDIT_MARKER,
                           audit_dmap) ||
      replace_unique_qword(handoff, handoff_len, HANDOFF_ENTRY_MARKER,
                           entry_va))
    return -0x2534;

  copy_bytes((void *)cave_ptr, hv_entry_stub, sizeof(hv_entry_stub));
  copy_bytes((void *)handoff_ptr, handoff, handoff_len);
  __asm__ volatile("mfence" : : : "memory");
  if (!bytes_equal((const void *)cave_ptr, hv_entry_stub,
                   sizeof(hv_entry_stub)) ||
      !bytes_equal((const void *)handoff_ptr, handoff, handoff_len))
    return -0x2532;
  return 0;
}

int final_handoff_0250(void) {
  volatile uint32_t *entry =
      (volatile uint32_t *)(args.ktext + HV_JUMP_TABLE +
                            HV_JUMP_TABLE_HYPERCALL_4);
  int64_t target = (int64_t)kernel_hv_entry_cave_offset -
                   (int64_t)HV_JUMP_TABLE;
  if (target != (int64_t)(int32_t)target ||
      *entry != HV_JUMP_TABLE_ORIGINAL_4)
    return -0x2540;

  ((volatile uint8_t*)args.marker_va)[6]=0x77;
  uart_marker("[K25:04 FINAL HANDOFF START]\n");
  *entry = (uint32_t)(int32_t)target;
  __asm__ volatile("mfence" : : : "memory");
  if (*entry != (uint32_t)(int32_t)target) {
    *entry = HV_JUMP_TABLE_ORIGINAL_4;
    return -0x2541;
  }

  smp_rendezvous(smp_no_rendevous_barrier,
                 (void (*)(void *))(args.ktext + KERNEL_HANDOFF_CAVE_OFFSET),
                 smp_no_rendevous_barrier, 0);
  *entry = HV_JUMP_TABLE_ORIGINAL_4;
  __asm__ volatile("mfence" : : : "memory");
  if (*entry != HV_JUMP_TABLE_ORIGINAL_4)
    return -0x2543;
  return -0x2542;
}
