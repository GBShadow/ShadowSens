#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hook.h"

static void require_eq_int(int actual, int expected, const char *label) {
    if (actual != expected) {
        fprintf(stderr, "FAIL %s: expected %d, got %d\n", label, expected, actual);
        exit(1);
    }
}

static void require_eq_u32(unsigned int actual, unsigned int expected, const char *label) {
    if (actual != expected) {
        fprintf(stderr, "FAIL %s: expected 0x%08X, got 0x%08X\n", label, expected, actual);
        exit(1);
    }
}

static void fill_nops(unsigned int *buf, int count) {
    for (int i = 0; i < count; i++) buf[i] = 0x00000000U;
}

static void test_decode_and_encode(void) {
    unsigned int target = 0;
    unsigned int inst = 0;
    require_eq_int(hook_decode_jump(0x08001234U, 0x80000000U, &target), 0, "valid J");
    require_eq_u32(target, 0x800048D0U, "valid J target");
    require_eq_int(hook_decode_jump(0x03E00008U, 0x80000000U, &target), -1, "reject jr ra");
    require_eq_int(hook_decode_jump(0x00000000U, 0x80000000U, &target), -1, "reject nop");
    require_eq_int(hook_decode_jump(0x0C001234U, 0x80000000U, &target), -1, "reject jal");

    require_eq_int(hook_encode_jal(0x88100040U, &inst), 0, "valid JAL encode");
    require_eq_u32(inst, 0x0E040010U, "JAL encoding");
    require_eq_int(hook_encode_jal(0U, &inst), -1, "reject zero target");
    require_eq_int(hook_encode_jal(0x88100041U, &inst), -1, "reject misaligned +1");
    require_eq_int(hook_encode_jal(0x88100042U, &inst), -1, "reject misaligned +2");
    require_eq_int(hook_encode_jal(0x88100043U, &inst), -1, "reject misaligned +3");
}

static void test_find_jal_bounds(void) {
    unsigned int buf[HOOK_SCAN_LIMIT + 4];
    int idx = -1;
    unsigned int target = 0;

    fill_nops(buf, HOOK_SCAN_LIMIT + 4);
    buf[1] = 0x0C002000U;
    require_eq_int(hook_find_jal_index(buf, HOOK_SCAN_LIMIT, &idx, &target), 0, "jal at 1");
    require_eq_int(idx, 1, "idx 1");
    require_eq_u32(target, 0x80008000U, "target 1");

    fill_nops(buf, HOOK_SCAN_LIMIT + 4);
    buf[10] = 0x0C003000U;
    require_eq_int(hook_find_jal_index(buf, HOOK_SCAN_LIMIT, &idx, &target), 0, "jal at 10");
    require_eq_int(idx, 10, "idx 10");

    fill_nops(buf, HOOK_SCAN_LIMIT + 4);
    buf[HOOK_SCAN_LIMIT - 1] = 0x0C004000U;
    require_eq_int(hook_find_jal_index(buf, HOOK_SCAN_LIMIT, &idx, &target), 0, "jal at boundary");
    require_eq_int(idx, HOOK_SCAN_LIMIT - 1, "idx boundary");

    fill_nops(buf, HOOK_SCAN_LIMIT + 4);
    buf[HOOK_SCAN_LIMIT] = 0x0C005000U; /* beyond scan limit */
    require_eq_int(hook_find_jal_index(buf, HOOK_SCAN_LIMIT + 4, &idx, &target), -1, "beyond scan limit rejected");

    fill_nops(buf, HOOK_SCAN_LIMIT + 4);
    buf[0] = 0x0C006000U; /* word 0 skipped per PSP wrapper convention */
    require_eq_int(hook_find_jal_index(buf, HOOK_SCAN_LIMIT, &idx, &target), -1, "jal only at word 0 skipped");
}

static void test_ctrl_two_phase_and_rollback(void) {
    unsigned int b0[16], b1[16], b2[16], b3[16];
    unsigned int orig0[16], orig1[16], orig2[16], orig3[16];
    unsigned int *bodies[4] = { b0, b1, b2, b3 };
    unsigned int common_jal = 0x0C012340U;
    unsigned int other_jal = 0x0C022220U;
    unsigned int hook_addr = 0x88200080U;
    unsigned int expected_patched = 0;
    unsigned int common_target = 0;
    CtrlHookSet set;

    require_eq_int(hook_encode_jal(hook_addr, &expected_patched), 0, "expected patched");

    /* Happy path + restore */
    for (int i = 0; i < 4; i++) {
        fill_nops(bodies[i], 16);
        bodies[i][2 + i] = common_jal;
    }
    memcpy(orig0, b0, sizeof(b0));
    memcpy(orig1, b1, sizeof(b1));
    memcpy(orig2, b2, sizeof(b2));
    memcpy(orig3, b3, sizeof(b3));

    require_eq_int(hook_install_ctrl_bodies(bodies, 16, hook_addr, &set, &common_target), 0, "install all 4");
    require_eq_int(set.count, 4, "count 4");
    require_eq_u32(common_target, 0x80048D00U, "common target");
    for (int i = 0; i < 4; i++) {
        require_eq_u32(bodies[i][2 + i], expected_patched, "patched slot");
    }
    hook_restore_ctrl_set(&set);
    require_eq_int(set.count, 0, "restored count 0");
    if (memcmp(b0, orig0, sizeof(b0)) != 0 || memcmp(b1, orig1, sizeof(b1)) != 0 ||
        memcmp(b2, orig2, sizeof(b2)) != 0 || memcmp(b3, orig3, sizeof(b3)) != 0) {
        fprintf(stderr, "FAIL restore did not match original bytes\n");
        exit(1);
    }

    /* Partial failure on each index 0..3 (missing JAL) leaves ALL 4 bodies untouched */
    for (int fail_idx = 0; fail_idx < 4; fail_idx++) {
        for (int i = 0; i < 4; i++) {
            fill_nops(bodies[i], 16);
            if (i != fail_idx) bodies[i][2 + i] = common_jal;
        }
        memcpy(orig0, b0, sizeof(b0));
        memcpy(orig1, b1, sizeof(b1));
        memcpy(orig2, b2, sizeof(b2));
        memcpy(orig3, b3, sizeof(b3));
        common_target = 0xDEADBEEFU;
        require_eq_int(hook_install_ctrl_bodies(bodies, 16, hook_addr, &set, &common_target), -1, "partial missing jal");
        require_eq_u32(common_target, 0U, "common target cleared on failure");
        require_eq_int(set.count, 0, "set count 0 on failure");
        if (memcmp(b0, orig0, sizeof(b0)) != 0 || memcmp(b1, orig1, sizeof(b1)) != 0 ||
            memcmp(b2, orig2, sizeof(b2)) != 0 || memcmp(b3, orig3, sizeof(b3)) != 0) {
            fprintf(stderr, "FAIL partial missing jal mutated body (fail_idx=%d)\n", fail_idx);
            exit(1);
        }
    }

    /* NULL body failure */
    for (int fail_idx = 0; fail_idx < 4; fail_idx++) {
        unsigned int *with_null[4] = { b0, b1, b2, b3 };
        for (int i = 0; i < 4; i++) {
            fill_nops(bodies[i], 16);
            bodies[i][2 + i] = common_jal;
        }
        with_null[fail_idx] = NULL;
        memcpy(orig0, b0, sizeof(b0));
        memcpy(orig1, b1, sizeof(b1));
        memcpy(orig2, b2, sizeof(b2));
        memcpy(orig3, b3, sizeof(b3));
        require_eq_int(hook_install_ctrl_bodies(with_null, 16, hook_addr, &set, &common_target), -1, "null body");
        if (memcmp(b0, orig0, sizeof(b0)) != 0 || memcmp(b1, orig1, sizeof(b1)) != 0 ||
            memcmp(b2, orig2, sizeof(b2)) != 0 || memcmp(b3, orig3, sizeof(b3)) != 0) {
            fprintf(stderr, "FAIL null body mutated instructions\n");
            exit(1);
        }
    }

    /* Target mismatch on body 2 leaves ALL 4 bodies untouched */
    for (int i = 0; i < 4; i++) {
        fill_nops(bodies[i], 16);
        bodies[i][2 + i] = (i == 2) ? other_jal : common_jal;
    }
    memcpy(orig0, b0, sizeof(b0));
    memcpy(orig1, b1, sizeof(b1));
    memcpy(orig2, b2, sizeof(b2));
    memcpy(orig3, b3, sizeof(b3));
    common_target = 0xDEADBEEFU;
    require_eq_int(hook_install_ctrl_bodies(bodies, 16, hook_addr, &set, &common_target), -1, "target mismatch");
    require_eq_u32(common_target, 0U, "target mismatch cleared common");
    require_eq_int(set.count, 0, "target mismatch count 0");
    if (memcmp(b0, orig0, sizeof(b0)) != 0 || memcmp(b1, orig1, sizeof(b1)) != 0 ||
        memcmp(b2, orig2, sizeof(b2)) != 0 || memcmp(b3, orig3, sizeof(b3)) != 0) {
        fprintf(stderr, "FAIL target mismatch mutated instructions\n");
        exit(1);
    }
}

int main(void) {
    test_decode_and_encode();
    test_find_jal_bounds();
    test_ctrl_two_phase_and_rollback();
    puts("PASS hook validation and rollback");
    return 0;
}
