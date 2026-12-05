#include "avc_spoof.h"
#include <linux/jump_label.h>
#include <linux/mutex.h>
#include <linux/version.h>

#include "kernel_compat.h"
#include "klog.h" // IWYU pragma: keep
#include "policy/feature.h"

/*
 * AVC log spoofing without kprobes.
 *
 * selinux_hide's own upstream implementation (upstream main, KSU_FEATURE_AVC_SPOOF)
 * installs a kprobe on slow_avc_audit(). That needs CONFIG_KPROBES, which in turn
 * depends on CONFIG_MODULES, and plenty of vendor non-GKI trees ship without
 * module support - so kprobes is simply not selectable there.
 *
 * When the kernel already carries susfs, there is no need for a probe at all:
 * susfs patches security/selinux/avc.c's avc_dump_query() with
 *
 *     if (static_branch_likely(&susfs_is_avc_log_spoofing_enabled)) {
 *             if (unlikely(tsid == susfs_ksu_sid)) { ... priv_app ... }
 *     }
 *
 * so all this feature has to do is flip that static key. The SIDs the hook
 * compares against (susfs_ksu_sid / susfs_priv_app_sid) are populated by
 * susfs_set_batch_sid() right after apply_kernelsu_rules(), which runs before
 * ksu_feature_apply_forced(), so a forced-on value still lands after the SIDs
 * are valid.
 *
 * The feature is reported as unsupported when the hook is missing, instead of
 * exposing a switch that silently does nothing.
 */
#if defined(KSU_COMPAT_HAS_SUSFS_AVC_SPOOF) && defined(CONFIG_KSU_SUSFS)

extern struct static_key_false susfs_is_avc_log_spoofing_enabled;

static DEFINE_MUTEX(avc_spoof_mutex);

static int avc_spoof_feature_get(u64 *value)
{
    *value = static_branch_likely(&susfs_is_avc_log_spoofing_enabled) ? 1 : 0;
    return 0;
}

static int avc_spoof_feature_set(u64 value)
{
    bool enable = value != 0;

    mutex_lock(&avc_spoof_mutex);
    if (enable)
        static_branch_enable(&susfs_is_avc_log_spoofing_enabled);
    else
        static_branch_disable(&susfs_is_avc_log_spoofing_enabled);
    pr_info("avc_spoof: set to %d\n", enable);
    mutex_unlock(&avc_spoof_mutex);

    return 0;
}

static const struct ksu_feature_handler avc_spoof_handler = {
    .feature_id = KSU_FEATURE_AVC_SPOOF,
    .name = "avc_spoof",
    .get_handler = avc_spoof_feature_get,
    .set_handler = avc_spoof_feature_set,
};

void __init ksu_avc_spoof_init(void)
{
    if (ksu_register_feature_handler(&avc_spoof_handler))
        pr_err("Failed to register avc_spoof feature handler\n");
}

void __exit ksu_avc_spoof_exit(void)
{
    ksu_unregister_feature_handler(KSU_FEATURE_AVC_SPOOF);
}

#else /* !(KSU_COMPAT_HAS_SUSFS_AVC_SPOOF && CONFIG_KSU_SUSFS) */

/*
 * No susfs hook in security/selinux/avc.c, and a kprobe needs CONFIG_KPROBES
 * (which needs CONFIG_MODULES). Leave the feature unregistered so the manager
 * keeps showing it as unsupported rather than flipping a switch that does
 * nothing.
 */
static int __maybe_unused avc_spoof_unavailable;

void __init ksu_avc_spoof_init(void)
{
}

void __exit ksu_avc_spoof_exit(void)
{
}

#endif /* KSU_COMPAT_HAS_SUSFS_AVC_SPOOF && CONFIG_KSU_SUSFS */
