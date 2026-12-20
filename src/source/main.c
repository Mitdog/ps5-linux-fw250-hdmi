#include "config_0250.h"
#include "fw250_early_resume.h"
#include "hv_defeat_0250.h"
#include "hv_defeat_0304.h"
#include "hv_defeat_0506.h"
#include "hv_defeat_0607.h"
#include "loader.h"
#include "loader_0250.h"
#include "prepare_0250.h"
#include "prepare_resume.h"
#include "staging_0250.h"
#include "utils.h"
#include <fcntl.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

/* Safety gate: fail before any kernel/hypervisor change if the USB
 * drive that holds the Linux images cannot be written. */
#define FW250_USB_CHECK_PATH "/mnt/usb0/mitdog-2.50-loader-usb-check.txt"

static int marker_usb_preflight(void) {
  FILE *f = fopen(FW250_USB_CHECK_PATH, "w");
  if (!f)
    return -1;
  return fclose(f) ? -1 : 0;
}

static __attribute__((noreturn)) void stop_0250(void) {
  for (;;)
    __asm__ volatile("pause");
}

static int rollback_0250(void) {
  if (staging_0250_rollback()) {
    notify("Firmware 2.50 staging rollback failed; cold reboot required.\n");
    stop_0250();
  }
  return -1;
}

static int boot_0250(void) {
  /* Fail safely before any kernel/hypervisor changes if results cannot
     be written to the same USB drive already holding bzImage/initrd.img. */
  if (marker_usb_preflight()) {
    notify("Mitdog 2.50 Linux Loader: USB check failed. No test launched.\n");
    return -1;
  }
  int prep_result;
  prep_result = staging_0250_begin();
  if (!prep_result) {
    prep_result = fetch_linux_0250(&linux_i);
  }
  if (!prep_result) {
    printf("Mitdog 2.50 Linux Loader\n");
    printf("Firmware: 2.50\n");
    printf("Graphics memory: %llu MiB\n",
           (unsigned long long)(linux_i.vram_size >> 20));
    printf("Ready. Put the PS5 in Rest Mode.\n");
    fflush(stdout);
  }

  if (!prep_result) {
    prep_result = prepare_kernel_stage_0250();
  }

  if (prep_result) {
    notify("Firmware 2.50 Linux staging failed.\n");
    return rollback_0250();
  }
  struct linux_info mapped = {0};
  uint8_t vbios[2] = {0};
  if (kernel_copyout(linux_i.linux_info, &mapped, sizeof(mapped)) ||
      memcmp(&mapped, &linux_i, sizeof(mapped)) ||
      kernel_copyout(ktext + env_offset.G_VBIOS, vbios, sizeof(vbios)) ||
      vbios[0] != 0x55 || vbios[1] != 0xAA) {
    notify("Firmware 2.50 final validation failed.\n");
    return rollback_0250();
  }

  // Prepare the hypervisor and Linux physical images BEFORE suspension.
  if (hv_defeat_0250()) {
    notify("FW250: hypervisor preparation failed; reboot before retry.\n");
    stop_0250();
  }

  notify("Mitdog 2.50 Linux Loader \xE2\x80\x94 ready. Put the PS5 in Rest Mode.");
  /* A hash pass precedes the actual Linux handoff. It MUST NOT be
   * mistaken for a Linux boot or used to restore the hook mid-handoff.
   * Poll for a terminal failure state; successful Linux replaces GameOS.
   */
  uint8_t m[7]={0};
  uint64_t address=fw250_marker_address();
  int status=0;
  /* Manual Rest Mode may take longer than five minutes. Never restore
   the wake hook merely because wall time has passed before wake-up.
   Explicit wake failure statuses below still end the monitor. */
  while (address) {
    if (kernel_copyout(address,m,sizeof(m))) break;
    if (m[3]==0xE2){status=2;break;}
    if (m[4]==0xE3){status=3;break;}
    if (m[2]==0xE1){status=4;break;}
    if (m[5]==0xE1){status=5;break;}
    if (m[6]==0xE2){status=6;break;}
    if (m[6]==0xE3){status=7;break;}
    sleep(1);
  }
  /* If Linux really boots, control never returns here from the PS5 kernel
   * context. This is a GameOS-return or timeout cleanup, not Linux success. */
  int restored=fw250_early_resume_restore();
  notify("Mitdog 2.50 Linux Loader: GameOS returned or wake timed out; status=%d restore=%d.\n",
         status,restored);
  return -1;
}

int main(void) {
  if (setup_env()) {
    notify("Something went wrong while initiating.\nPlease make sure your fw "
           "is supported.");
    return -1;
  }

  if (fw == 0x0250)
    return boot_0250();

  if (fetch_linux(&linux_i)) {
    notify("Something went wrong while installing linux files.\n");
    return -1;
  }

  void *shellcode_kernel;
  size_t shellcode_kernel_len;
  if (prepare_resume(&shellcode_kernel, &shellcode_kernel_len)) {
    notify("Something went wrong while preparing resume.\n");
    return -1;
  }

  if ((0x0300 <= fw) && (fw < 0x0500)) {
    if (hv_defeat_0304(shellcode_kernel, shellcode_kernel_len))
      goto err;
  } else if ((0x0500 <= fw) && (fw < 0x0650)) {
    if (hv_defeat_0506(shellcode_kernel, shellcode_kernel_len))
      goto err;
  } else if ((0x0650 <= fw) && (fw < 0x0800)) {
    if (hv_defeat_0607(shellcode_kernel, shellcode_kernel_len))
      goto err;
  } else {
    goto err;
  }

  notify("Mitdog 2.50 Linux Loader \xE2\x80\x94 ready. Put the PS5 in Rest Mode.");

  sleep(5);
  enter_rest_mode();

  while (1) {
    sleep(30);
  }

  return 0;

err:
  notify("Something went wrong while defeating Hypervisor.\nPlease make sure "
         "your fw is supported.");
  return -1;
}
