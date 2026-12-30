#include <string.h>
#include "hook.h"

#define MIPS_OP_MASK   0xFC000000U
#define MIPS_ADDR_MASK 0x03FFFFFFU
#define MIPS_OP_J      0x08000000U
#define MIPS_OP_JAL    0x0C000000U
#define MIPS_KSEG0     0x80000000U

int hook_decode_jump(unsigned int inst, unsigned int base_hi, unsigned int* target_out)
{
	if (!target_out) return -1;
	if ((inst & MIPS_OP_MASK) != MIPS_OP_J) return -1;
	*target_out = base_hi | ((inst & MIPS_ADDR_MASK) << 2);
	return 0;
}

int hook_encode_jal(unsigned int target_addr, unsigned int* inst_out)
{
	if (!inst_out || target_addr == 0 || (target_addr & 3U) != 0) return -1;
	*inst_out = MIPS_OP_JAL | ((target_addr & 0x0FFFFFFFU) >> 2);
	return 0;
}

int hook_find_jal_index(const unsigned int* words, int max_words, int* index_out, unsigned int* target_out)
{
	int limit;
	int i;
	if (!words || max_words < 2 || !index_out || !target_out) return -1;
	limit = max_words < HOOK_SCAN_LIMIT ? max_words : HOOK_SCAN_LIMIT;
	for (i = 1; i < limit; i++) {
		if ((words[i] & MIPS_OP_MASK) == MIPS_OP_JAL) {
			*index_out = i;
			*target_out = MIPS_KSEG0 | ((words[i] & MIPS_ADDR_MASK) << 2);
			return 0;
		}
	}
	return -1;
}

int hook_prepare_body(unsigned int* body, int max_words, unsigned int hook_addr, HookRecord* record)
{
	int index = 0;
	unsigned int original_target = 0;
	unsigned int patched_inst = 0;

	if (!record) return -1;
	memset(record, 0, sizeof(*record));
	if (!body) return -1;
	if (hook_find_jal_index(body, max_words, &index, &original_target) != 0) return -1;
	if (hook_encode_jal(hook_addr, &patched_inst) != 0) return -1;

	record->patch_addr = &body[index];
	record->original_inst = body[index];
	record->patched_inst = patched_inst;
	record->original_target = original_target;
	record->installed = 0;
	return 0;
}

int hook_apply_record(HookRecord* record)
{
	if (!record || !record->patch_addr) return -1;
	*record->patch_addr = record->patched_inst;
	record->installed = 1;
	return 0;
}

void hook_restore_record(HookRecord* record)
{
	if (record && record->installed && record->patch_addr) {
		*record->patch_addr = record->original_inst;
		record->installed = 0;
	}
}

int hook_install_ctrl_bodies(unsigned int* bodies[4], int max_words, unsigned int hook_addr, CtrlHookSet* set, unsigned int* common_target_out)
{
	int i;
	unsigned int common_target = 0;

	if (!bodies || !set || !common_target_out) return -1;
	memset(set, 0, sizeof(*set));
	*common_target_out = 0;

	/* Phase 1: read-only validation and target consistency check */
	for (i = 0; i < 4; i++) {
		if (hook_prepare_body(bodies[i], max_words, hook_addr, &set->hooks[i]) != 0) {
			memset(set, 0, sizeof(*set));
			return -1;
		}
		if (i == 0) {
			common_target = set->hooks[0].original_target;
		} else if (set->hooks[i].original_target != common_target) {
			memset(set, 0, sizeof(*set));
			return -1;
		}
	}

	/* Phase 2: publish common target before patching any instruction */
	*common_target_out = common_target;
	set->common_target = common_target;
	for (i = 0; i < 4; i++) {
		if (hook_apply_record(&set->hooks[i]) != 0) {
			hook_restore_ctrl_set(set);
			*common_target_out = 0;
			return -1;
		}
		set->count = i + 1;
	}
	return 0;
}

void hook_restore_ctrl_set(CtrlHookSet* set)
{
	int i;
	if (!set) return;
	for (i = 3; i >= 0; i--)
		hook_restore_record(&set->hooks[i]);
	set->count = 0;
	set->common_target = 0;
}

#ifdef BUILD_PLUGIN
#include <pspkernel.h>
#include <pspsdk.h>
#include <psputilsforkernel.h>

static void flush_hook_caches(void)
{
	sceKernelDcacheWritebackInvalidateAll();
	sceKernelIcacheInvalidateAll();
}

int hook_install_single(const unsigned int* jump, void* hook, HookRecord* record, void** original_out)
{
	unsigned int target = 0;
	int intc;

	if (!jump || !hook || !record || !original_out) return -1;
	*original_out = 0;
	memset(record, 0, sizeof(*record));
	if (hook_decode_jump(*jump, MIPS_KSEG0, &target) != 0) return -1;
	if (hook_prepare_body((unsigned int*)target, HOOK_SCAN_LIMIT, (unsigned int)hook, record) != 0) return -1;

	intc = pspSdkDisableInterrupts();
	*original_out = (void*)record->original_target;
	hook_apply_record(record);
	flush_hook_caches();
	pspSdkEnableInterrupts(intc);
	return 0;
}

int hook_install_ctrl(const unsigned int* jumps[4], void* hook, CtrlHookSet* set, void** common_out)
{
	unsigned int* bodies[4];
	unsigned int common_target = 0;
	int i;
	int intc;

	if (!jumps || !hook || !set || !common_out) return -1;
	memset(set, 0, sizeof(*set));
	*common_out = 0;

	for (i = 0; i < 4; i++) {
		unsigned int target = 0;
		if (!jumps[i] || hook_decode_jump(*jumps[i], MIPS_KSEG0, &target) != 0)
			return -1;
		bodies[i] = (unsigned int*)target;
	}

	/* Phase 1: prepare all records without mutating any instruction */
	for (i = 0; i < 4; i++) {
		if (hook_prepare_body(bodies[i], HOOK_SCAN_LIMIT, (unsigned int)hook, &set->hooks[i]) != 0) {
			memset(set, 0, sizeof(*set));
			return -1;
		}
		if (i == 0) {
			common_target = set->hooks[0].original_target;
		} else if (set->hooks[i].original_target != common_target) {
			memset(set, 0, sizeof(*set));
			return -1;
		}
	}

	/* Phase 2: publish common target before patching live code */
	intc = pspSdkDisableInterrupts();
	*common_out = (void*)common_target;
	set->common_target = common_target;
	for (i = 0; i < 4; i++) {
		if (hook_apply_record(&set->hooks[i]) != 0) {
			hook_restore_ctrl_set(set);
			*common_out = 0;
			flush_hook_caches();
			pspSdkEnableInterrupts(intc);
			return -1;
		}
		set->count = i + 1;
	}
	flush_hook_caches();
	pspSdkEnableInterrupts(intc);
	return 0;
}

void hook_uninstall_single(HookRecord* record, void** original_out)
{
	int intc;
	if (!record) return;
	intc = pspSdkDisableInterrupts();
	hook_restore_record(record);
	flush_hook_caches();
	if (original_out) *original_out = 0;
	pspSdkEnableInterrupts(intc);
}

void hook_uninstall_ctrl(CtrlHookSet* set, void** common_out)
{
	int intc;
	if (!set) return;
	intc = pspSdkDisableInterrupts();
	hook_restore_ctrl_set(set);
	flush_hook_caches();
	if (common_out) *common_out = 0;
	pspSdkEnableInterrupts(intc);
}
#endif
