#ifndef __KSU_H_AVC_SPOOF
#define __KSU_H_AVC_SPOOF

/*
 * AVC 日志伪装：让审计日志里由 ksu/su 域产生的 avc denied 记录，目标上下文显示成
 * priv_app，而不是暴露 root 的存在。
 *
 * 门禁见 KSU_COMPAT_HAS_SUSFS_AVC_SPOOF：只有内核的 security/selinux/avc.c 里
 * 真的有 susfs 打进去的那段 static key 钩子时才会注册这个特性；否则不注册，
 * 管理器会按"内核不支持"显示（跟没这个功能一样）。
 */
void __init ksu_avc_spoof_init(void);
void ksu_avc_spoof_exit(void);

#endif
