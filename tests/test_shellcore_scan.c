#include "shellcore_scan.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const unsigned char k_sbl_sig[SHELLCORE_SCAN_SBL_SIG_LEN] = {
    0x41, 0xB8, 0x0B, 0x00, 0x94, 0x80
};
static const unsigned char k_rif_expiry_hdr[7] = {
    0xB8, 0x0F, 0x00, 0xE9, 0x80, 0x0F, 0x82
};
static const unsigned char k_rif_ioctl_sig[SHELLCORE_SCAN_RIF_IOCTL_SIG_LEN] = {
    0x89, 0xF8, 0x85, 0xFF, 0x78, 0x01, 0xC3, 0x8D, 0x88
};

struct expiry_cb_ctx {
    uint64_t hits[8];
    size_t count;
    uint64_t accept_off;
    int accept_any;
};

static int on_expiry(uint64_t cand_off, void* raw_ctx)
{
    struct expiry_cb_ctx* ctx = raw_ctx;
    if(ctx->count < sizeof(ctx->hits) / sizeof(ctx->hits[0]))
        ctx->hits[ctx->count] = cand_off;
    ctx->count++;
    if(ctx->accept_any || cand_off == ctx->accept_off)
        return 1;
    return 0;
}

static void run_scan(const unsigned char* image, size_t len, size_t fail_chunk,
                     struct shellcore_scan_state* st)
{
    unsigned char* buf = calloc(1, SHELLCORE_SCAN_TAIL_KEEP + SHELLCORE_SCAN_CHUNK);
    assert(buf != NULL);
    size_t tail = 0;
    for(size_t off = 0; off < len; off += SHELLCORE_SCAN_CHUNK)
    {
        if(off == fail_chunk)
        {
            tail = 0;
            continue;
        }
        size_t primary = len - off;
        if(primary > SHELLCORE_SCAN_CHUNK)
            primary = SHELLCORE_SCAN_CHUNK;
        memcpy(buf + tail, image + off, primary);
        size_t total = tail + primary;
        size_t base_off = off - tail;
        shellcore_scan_window(buf, tail, total, base_off, st);
        tail = total < SHELLCORE_SCAN_TAIL_KEEP ? total : SHELLCORE_SCAN_TAIL_KEEP;
        memmove(buf, buf + total - tail, tail);
    }
    free(buf);
}

int main(void)
{
    /* NULL and tiny inputs must be harmless under ASan/UBSan. */
    struct shellcore_scan_state empty = {0};
    shellcore_scan_window(NULL, 0, 0, 0, &empty);
    shellcore_scan_window((const unsigned char*)"1234", 0, 4, 0, NULL);
    shellcore_scan_window((const unsigned char*)"12345", 0, 5, 0, &empty);
    assert(empty.rif_ioctl_matches == 0);

    /* 1. Every split across the 4 KiB chunk boundary for rif_ioctl_result. */
    for(size_t split = 1; split < sizeof(k_rif_ioctl_sig); split++)
    {
        size_t len = SHELLCORE_SCAN_CHUNK * 2;
        unsigned char* img = calloc(1, len);
        assert(img != NULL);
        size_t pos = SHELLCORE_SCAN_CHUNK - split;
        memcpy(img + pos, k_rif_ioctl_sig, sizeof(k_rif_ioctl_sig));
        struct shellcore_scan_state st = {0};
        run_scan(img, len, SIZE_MAX, &st);
        assert(st.rif_ioctl_found == 1);
        assert(st.rif_ioctl_matches == 1);
        assert(st.rif_ioctl_site == pos);
        free(img);
    }

    /* 2. Duplicate rif_ioctl_result (boundary + interior) -> matches == 2. */
    {
        size_t len = SHELLCORE_SCAN_CHUNK * 3;
        unsigned char* img = calloc(1, len);
        assert(img != NULL);
        memcpy(img + SHELLCORE_SCAN_CHUNK - 4, k_rif_ioctl_sig, sizeof(k_rif_ioctl_sig));
        memcpy(img + SHELLCORE_SCAN_CHUNK * 2 + 123, k_rif_ioctl_sig, sizeof(k_rif_ioctl_sig));
        struct shellcore_scan_state st = {0};
        run_scan(img, len, SIZE_MAX, &st);
        assert(st.rif_ioctl_matches == 2);
        assert(st.rif_ioctl_site == SHELLCORE_SCAN_CHUNK - 4);
        free(img);
    }

    /* 3. Signature ending on the exact last byte of the image. */
    {
        size_t len = SHELLCORE_SCAN_CHUNK + 20;
        unsigned char* img = calloc(1, len);
        assert(img != NULL);
        size_t pos = len - sizeof(k_rif_ioctl_sig);
        memcpy(img + pos, k_rif_ioctl_sig, sizeof(k_rif_ioctl_sig));
        struct shellcore_scan_state st = {0};
        run_scan(img, len, SIZE_MAX, &st);
        assert(st.rif_ioctl_matches == 1);
        assert(st.rif_ioctl_site == pos);
        free(img);
    }

    /* 4. Every split across 4 KiB for 11-byte rif_expiry header + false positive skip. */
    for(size_t split = 1; split < SHELLCORE_SCAN_RIF_EXPIRY_HDR_LEN; split++)
    {
        size_t len = SHELLCORE_SCAN_CHUNK * 2;
        unsigned char* img = calloc(1, len);
        assert(img != NULL);
        size_t pos = SHELLCORE_SCAN_CHUNK - split;
        memcpy(img + pos, k_rif_expiry_hdr, sizeof(k_rif_expiry_hdr));
        struct expiry_cb_ctx ctx = { .accept_any = 1 };
        struct shellcore_scan_state st = {
            .on_rif_expiry = on_expiry,
            .rif_expiry_ctx = &ctx,
        };
        run_scan(img, len, SIZE_MAX, &st);
        assert(st.rif_expiry_found == 1);
        assert(ctx.count == 1);
        assert(ctx.hits[0] == pos);
        free(img);
    }
    {
        size_t len = SHELLCORE_SCAN_CHUNK * 2;
        unsigned char* img = calloc(1, len);
        assert(img != NULL);
        size_t first = 128;
        size_t second = SHELLCORE_SCAN_CHUNK - 3;
        size_t third = SHELLCORE_SCAN_CHUNK + 200;
        memcpy(img + first, k_rif_expiry_hdr, sizeof(k_rif_expiry_hdr));
        memcpy(img + second, k_rif_expiry_hdr, sizeof(k_rif_expiry_hdr));
        memcpy(img + third, k_rif_expiry_hdr, sizeof(k_rif_expiry_hdr));
        struct expiry_cb_ctx ctx = { .accept_off = second };
        struct shellcore_scan_state st = {
            .on_rif_expiry = on_expiry,
            .rif_expiry_ctx = &ctx,
        };
        run_scan(img, len, SIZE_MAX, &st);
        assert(st.rif_expiry_found == 1);
        assert(ctx.count == 2);
        assert(ctx.hits[0] == first && ctx.hits[1] == second);
        free(img);
    }

    /* 5. sbl_deact lookback spanning chunk 0 -> chunk 1 (both je rel8 and je rel32). */
    {
        size_t len = SHELLCORE_SCAN_CHUNK * 2;
        unsigned char* img = calloc(1, len);
        assert(img != NULL);
        size_t call_off = SHELLCORE_SCAN_CHUNK - 20;
        size_t test_off = call_off + 7;
        size_t sig_off = SHELLCORE_SCAN_CHUNK + 2;
        img[call_off] = 0xE8;
        img[test_off] = 0x85;
        img[test_off + 1] = 0xC0;
        img[test_off + 2] = 0x74;
        memcpy(img + sig_off, k_sbl_sig, sizeof(k_sbl_sig));
        struct shellcore_scan_state st = { .want_sbl_deact = 1 };
        run_scan(img, len, SIZE_MAX, &st);
        assert(st.sbl_deact_found == 1);
        assert(st.sbl_deact_off == test_off);
        free(img);
    }
    {
        size_t len = SHELLCORE_SCAN_CHUNK * 2;
        unsigned char* img = calloc(1, len);
        assert(img != NULL);
        size_t call_off = SHELLCORE_SCAN_CHUNK - 24;
        size_t test_off = call_off + 6;
        size_t sig_off = SHELLCORE_SCAN_CHUNK + 1;
        img[call_off] = 0xE8;
        img[test_off] = 0x85;
        img[test_off + 1] = 0xC0;
        img[test_off + 2] = 0x0F;
        img[test_off + 3] = 0x84;
        memcpy(img + sig_off, k_sbl_sig, sizeof(k_sbl_sig));
        struct shellcore_scan_state st = { .want_sbl_deact = 1 };
        run_scan(img, len, SIZE_MAX, &st);
        assert(st.sbl_deact_found == 1);
        assert(st.sbl_deact_off == test_off);
        free(img);
    }

    /* 6. Read failure resets tail cleanly and recovers on subsequent chunks. */
    {
        size_t len = SHELLCORE_SCAN_CHUNK * 3;
        unsigned char* img = calloc(1, len);
        assert(img != NULL);
        memcpy(img + SHELLCORE_SCAN_CHUNK - 3, k_rif_ioctl_sig, sizeof(k_rif_ioctl_sig));
        memcpy(img + SHELLCORE_SCAN_CHUNK * 2 + 5, k_rif_ioctl_sig, sizeof(k_rif_ioctl_sig));
        struct shellcore_scan_state st = {0};
        run_scan(img, len, SHELLCORE_SCAN_CHUNK, &st);
        assert(st.rif_ioctl_matches == 1);
        assert(st.rif_ioctl_site == SHELLCORE_SCAN_CHUNK * 2 + 5);
        free(img);
    }

    puts("test_shellcore_scan: OK");
    return 0;
}
