#ifndef JOYSENS_HOOK_H
#define JOYSENS_HOOK_H

#define HOOK_SCAN_LIMIT 64

typedef struct HookRecord
{
	unsigned int* patch_addr;
	unsigned int original_inst;
	unsigned int patched_inst;
	unsigned int original_target;
	int installed;
} HookRecord;

typedef struct CtrlHookSet
{
	HookRecord hooks[4];
	unsigned int common_target;
	int count;
} CtrlHookSet;

int hook_decode_jump(unsigned int inst, unsigned int base_hi, unsigned int* target_out);
int hook_encode_jal(unsigned int target_addr, unsigned int* inst_out);
int hook_find_jal_index(const unsigned int* words, int max_words, int* index_out, unsigned int* target_out);
int hook_prepare_body(unsigned int* body, int max_words, unsigned int hook_addr, HookRecord* record);
int hook_apply_record(HookRecord* record);
void hook_restore_record(HookRecord* record);
int hook_install_ctrl_bodies(unsigned int* bodies[4], int max_words, unsigned int hook_addr, CtrlHookSet* set, unsigned int* common_target_out);
void hook_restore_ctrl_set(CtrlHookSet* set);

#ifdef BUILD_PLUGIN
int hook_install_single(const unsigned int* jump, void* hook, HookRecord* record, void** original_out);
int hook_install_ctrl(const unsigned int* jumps[4], void* hook, CtrlHookSet* set, void** common_out);
void hook_uninstall_single(HookRecord* record, void** original_out);
void hook_uninstall_ctrl(CtrlHookSet* set, void** common_out);
#endif

#endif
