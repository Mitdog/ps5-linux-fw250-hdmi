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
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

/* USB report survives loss of the ELF-loader socket when the system sleeps.
 * All file operations occur in normal userland, NEVER in the wake trampoline.
 */
#define FW250_MARKER_USB_REPORT "/mnt/usb0/cr0wtom-rest-v1-0-result.txt"

static int marker_usb_event(const char *tag, int value) {
  FILE *f = fopen(FW250_MARKER_USB_REPORT, "a");
  if (!f) {
    printf("[FW250-MARKER-USB] WRITE FAILED tag=%s errno=%d\n", tag, errno);
    fflush(stdout);
    return -1;
  }
  int fail = fprintf(f, "%s value=%d\n", tag, value) < 0;
  if (fflush(f)) fail = 1;
  /* Some PS5 USB filesystems may not implement fsync; fclose is primary. */
  if (fclose(f)) fail = 1;
  printf("[FW250-MARKER-USB] %s value=%d saved=%s\n",
         tag, value, fail ? "NO" : "YES");
  fflush(stdout);
  return fail ? -1 : 0;
}

static int marker_usb_preflight(void) {
  FILE *f = fopen(FW250_MARKER_USB_REPORT, "w");
  if (!f) {
    printf("[FW250-MARKER-USB] ERROR: cannot write %s (errno=%d)\n",
           FW250_MARKER_USB_REPORT, errno);
    fflush(stdout);
    return -1;
  }
  int fail = fprintf(f, "CR0WTOM REST V1.0 FULL LINUX EXPERIMENT\n") < 0;
  if (fflush(f)) fail = 1;
  if (fclose(f)) fail = 1;
  if (fail) return -1;
  return marker_usb_event("USB_PREFLIGHT_PASS", 0);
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
    notify("FW250-MARKER: USB report not writable. No test launched.\n");
    return -1;
  }
  int prep_result;
  printf("[FW250-PREP] 01 staging begin\n"); fflush(stdout);
  prep_result = staging_0250_begin();
  printf("[FW250-PREP] 01 result=%d\n", prep_result); fflush(stdout);

  if (!prep_result) {
    printf("[FW250-PREP] 02 fetch Linux begin\n"); fflush(stdout);
    prep_result = fetch_linux_0250(&linux_i);
    printf("[FW250-PREP] 02 result=%d\n", prep_result); fflush(stdout);
  }

  if (!prep_result) {
    printf("[FW250-PREP] 03 kernel stage begin\n"); fflush(stdout);
    prep_result = prepare_kernel_stage_0250();
    printf("[FW250-PREP] 03 result=%d\n", prep_result); fflush(stdout);
  }

  if (prep_result) {
    notify("Firmware 2.50 Linux staging failed.\n");
    return rollback_0250();
  }
  printf("[FW250-PREP] 04 staging complete\n"); fflush(stdout);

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
  notify("FW250: preparing Linux memory and hypervisor before Rest Mode.\n");
  if (hv_defeat_0250()) {
    notify("FW250: hypervisor preparation failed; reboot before retry.\n");
    stop_0250();
  }

  notify("FW250: HV and wake entry installed.\n");
  notify("CR0WTOM REST V1.0: READY. Enter full Rest Mode, wake normally.\n"
         "EXPERIMENTAL FULL LINUX WAKE HANDOFF ENABLED.\n");
  printf("[CR0W-REST-V1] READY: wake-time image verification AND full Linux handoff armed\n");
  marker_usb_event("ARMED_ENTER_REST_MODE",0);
  fflush(stdout);

  /* A hash pass precedes the actual Linux handoff. It MUST NOT be
   * mistaken for a Linux boot or used to restore the hook mid-handoff.
   * Poll for a terminal failure state; successful Linux replaces GameOS.
   */
  uint8_t m[7]={0};
  uint64_t address=fw250_marker_address();
  int status=0, hash_reported=0, entry_reported=0;
  /* Manual Rest Mode may take longer than five minutes. Never restore
   the wake hook merely because wall time has passed before wake-up.
   Explicit wake failure statuses below still end the monitor. */
  for (int elapsed=0;address;elapsed++) {
    if (kernel_copyout(address,m,sizeof(m))) break;
    if (m[0]==0xA5 && m[1]==0x5A && m[2]==0xC3 &&
        m[3]==0xD4 && m[4]==0xE5 && !hash_reported) {
      marker_usb_event("WAKE_SOURCE_HASH_PASS_ONLY",elapsed);
      hash_reported=1;
    }
    if (m[6]==0xF2 && !entry_reported) {
      marker_usb_event("HV_ENTRY_INSTALLED_NOT_LINUX",elapsed);
      entry_reported=1;
    }
    if (m[3]==0xE2){status=2;marker_usb_event("FAIL_BZ_PAGE_HASH",elapsed);break;}
    if (m[4]==0xE3){status=3;marker_usb_event("FAIL_INITRD_PAGE_HASH",elapsed);break;}
    if (m[2]==0xE1){status=4;marker_usb_event("FAIL_WAKE_SENTINEL",elapsed);break;}
    if (m[5]==0xE1){status=5;marker_usb_event("FAIL_PREPARE_LINUX",elapsed);break;}
    if (m[6]==0xE2){status=6;marker_usb_event("FAIL_INSTALL_HV_ENTRY",elapsed);break;}
    if (m[6]==0xE3){status=7;marker_usb_event("FAIL_FINAL_HANDOFF_RETURNED",elapsed);break;}
    sleep(1);
  }
  /* If Linux really boots, control never returns here from the PS5 kernel
   * context. This is a GameOS-return or timeout cleanup, not Linux success. */
  int restored=fw250_early_resume_restore();
  printf("[CR0W-REST-V1] m=%02x/%02x/%02x/%02x/%02x/%02x/%02x status=%d restore=%d\n",
         m[0],m[1],m[2],m[3],m[4],m[5],m[6],status,restored);
  fflush(stdout);
  marker_usb_event("RESTORE_HOOK_RESULT",restored);
  notify("CR0W REST V1: GameOS returned or report timed out; status=%d restore=%d.\n",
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

  notify("Finished preparation. Going to rest mode in 5 seconds.\nPlease wait "
         "for the orange light to stop "
         "blinking and then wakeup to Linux :)\n");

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
