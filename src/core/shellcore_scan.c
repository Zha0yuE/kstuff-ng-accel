#include "shellcore_scan.h"
#include <string.h>

static size_t window_start_for(size_t tail, size_t sig_len)
{
    return tail >= sig_len - 1 ? tail - (sig_len - 1) : 0;
}

static void scan_sbl_deact(const unsigned char* buf, size_t tail, size_t total,
                           uint64_t base_off, struct shellcore_scan_state* st)
{
    static const unsigned char sig[SHELLCORE_SCAN_SBL_SIG_LEN] = {
        0x41, 0xB8, 0x0B, 0x00, 0x94, 0x80
    };
    if(total < SHELLCORE_SCAN_SBL_SIG_LEN)
        return;
    const size_t limit = total - (SHELLCORE_SCAN_SBL_SIG_LEN - 1);
    size_t pos = window_start_for(tail, SHELLCORE_SCAN_SBL_SIG_LEN);
    while(pos < limit && !st->sbl_deact_found)
    {
        const unsigned char* hit = memchr(buf + pos, sig[0], limit - pos);
        if(!hit)
            break;
        size_t i = (size_t)(hit - buf);
        pos = i + 1;
        if(memcmp(hit + 1, sig + 1, SHELLCORE_SCAN_SBL_SIG_LEN - 1) != 0)
            continue;
        size_t j_start = i > SHELLCORE_SCAN_SBL_LOOKBACK
                       ? i - SHELLCORE_SCAN_SBL_LOOKBACK : 0;
        for(size_t j = j_start; j < i && !st->sbl_deact_found; j++)
        {
            if(buf[j] != 0xE8)
                continue;
            for(size_t k = 5; k < 24 && j + k + 2 < i; k++)
            {
                size_t at = j + k;
                if(buf[at] == 0x85 && buf[at + 1] == 0xC0 &&
                   ((at + 4 <= i && buf[at + 2] == 0x74) ||
                    (at + 8 <= i && buf[at + 2] == 0x0F &&
                     buf[at + 3] == 0x84)))
                {
                    st->sbl_deact_found = 1;
                    st->sbl_deact_off = base_off + at;
                    break;
                }
            }
        }
    }
}

static void scan_rif_expiry(const unsigned char* buf, size_t tail, size_t total,
                            uint64_t base_off, struct shellcore_scan_state* st)
{
    static const unsigned char hdr[7] = {
        0xB8, 0x0F, 0x00, 0xE9, 0x80, 0x0F, 0x82
    };
    if(!st->on_rif_expiry || total < SHELLCORE_SCAN_RIF_EXPIRY_HDR_LEN)
        return;
    const size_t limit = total - (SHELLCORE_SCAN_RIF_EXPIRY_HDR_LEN - 1);
    size_t pos = window_start_for(tail, SHELLCORE_SCAN_RIF_EXPIRY_HDR_LEN);
    while(pos < limit && !st->rif_expiry_found)
    {
        const unsigned char* hit = memchr(buf + pos, hdr[0], limit - pos);
        if(!hit)
            break;
        size_t i = (size_t)(hit - buf);
        pos = i + 1;
        if(memcmp(hit + 1, hdr + 1, sizeof(hdr) - 1) != 0)
            continue;
        if(st->on_rif_expiry(base_off + i, st->rif_expiry_ctx) > 0)
        {
            st->rif_expiry_found = 1;
            break;
        }
    }
}

static void scan_rif_ioctl(const unsigned char* buf, size_t tail, size_t total,
                           uint64_t base_off, struct shellcore_scan_state* st)
{
    static const unsigned char sig[SHELLCORE_SCAN_RIF_IOCTL_SIG_LEN] = {
        0x89, 0xF8, 0x85, 0xFF, 0x78, 0x01, 0xC3, 0x8D, 0x88
    };
    if(total < SHELLCORE_SCAN_RIF_IOCTL_SIG_LEN)
        return;
    const size_t limit = total - (SHELLCORE_SCAN_RIF_IOCTL_SIG_LEN - 1);
    size_t pos = window_start_for(tail, SHELLCORE_SCAN_RIF_IOCTL_SIG_LEN);
    while(pos < limit)
    {
        const unsigned char* hit = memchr(buf + pos, sig[0], limit - pos);
        if(!hit)
            break;
        size_t i = (size_t)(hit - buf);
        pos = i + 1;
        if(memcmp(hit + 1, sig + 1, SHELLCORE_SCAN_RIF_IOCTL_SIG_LEN - 1) != 0)
            continue;
        st->rif_ioctl_matches++;
        if(!st->rif_ioctl_found)
        {
            st->rif_ioctl_found = 1;
            st->rif_ioctl_site = base_off + i;
        }
    }
}

void shellcore_scan_window(const unsigned char* buf, size_t tail, size_t total,
                           uint64_t base_off, struct shellcore_scan_state* st)
{
    if(!buf || !st)
        return;
    if(st->want_sbl_deact && !st->sbl_deact_found)
        scan_sbl_deact(buf, tail, total, base_off, st);
    if(!st->rif_expiry_found)
        scan_rif_expiry(buf, tail, total, base_off, st);
    scan_rif_ioctl(buf, tail, total, base_off, st);
}
