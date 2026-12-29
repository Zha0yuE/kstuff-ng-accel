#pragma once
#include <stddef.h>
#include <stdint.h>

/* Pipe-backed copyout() is bounded to 4 KiB per transfer. Keep enough overlap
 * across chunks for the 96-byte sbl_deact lookback plus the 6-byte signature. */
enum {
    SHELLCORE_SCAN_CHUNK = 4 * 1024,
    SHELLCORE_SCAN_SBL_LOOKBACK = 96,
    SHELLCORE_SCAN_SBL_SIG_LEN = 6,
    SHELLCORE_SCAN_RIF_EXPIRY_HDR_LEN = 11,
    SHELLCORE_SCAN_RIF_IOCTL_SIG_LEN = 9,
    SHELLCORE_SCAN_TAIL_KEEP = SHELLCORE_SCAN_SBL_LOOKBACK + SHELLCORE_SCAN_SBL_SIG_LEN,
};

typedef int (*shellcore_rif_expiry_cb)(uint64_t cand_off, void* ctx);

struct shellcore_scan_state {
    int want_sbl_deact;
    int sbl_deact_found;
    uint64_t sbl_deact_off;

    int rif_expiry_found;
    shellcore_rif_expiry_cb on_rif_expiry;
    void* rif_expiry_ctx;

    int rif_ioctl_found;
    uint64_t rif_ioctl_site;
    int rif_ioctl_matches;
};

/* Scan one contiguous sliding window buf[0..total) covering text offsets
 * [base_off, base_off + total), where buf[0..tail) overlaps the prior chunk.
 * Each matcher starts at the earliest index whose signature ends at >= tail,
 * guaranteeing zero missed boundary signatures and zero duplicate matches. */
void shellcore_scan_window(const unsigned char* buf, size_t tail, size_t total,
                           uint64_t base_off, struct shellcore_scan_state* st);
