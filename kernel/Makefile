obj-$(CONFIG_KSU) := ksu.o
ksu-y := ksu_main.o

ccflags-y += -I$(srctree)/security/selinux -I$(srctree)/security/selinux/include
ccflags-y += -I$(objtree)/security/selinux -include $(srctree)/include/uapi/asm-generic/errno.h

ifeq ($(filter /%,$(src)),)
KSU_KERNEL_DIR := $(srctree)/$(src)
else
KSU_KERNEL_DIR := $(src)
endif

ifeq ($(CONFIG_KSU_SUSFS), y)
## As we are building gki only, no KBUILD_EXTMOD is needed
## Since there is still a build error for 6.12 as $(src) returns absolute path, so here we just hardcode it
ccflags-y += -I$(srctree)/drivers/kernelsu -I$(srctree)/drivers/kernelsu/include
else
ccflags-y += -I$(KSU_KERNEL_DIR) -I$(KSU_KERNEL_DIR)/include
endif

MDIR    := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))

# ===== preinit runner =====
KSU_UAPI_INC := $(objtree)/usr/include
ifneq ($(wildcard $(KSU_UAPI_INC)/linux/unistd.h),)
ksu-y += preinit/preinit.o preinit/blob.o

KSU_RUNNER_CFLAGS := $(CLANG_FLAGS) -std=gnu11 -Os -Wall \
	-nostdinc -isystem $(shell $(CC) -print-file-name=include) \
	-I$(KSU_KERNEL_DIR)/preinit/runner/nolibc -I$(KSU_UAPI_INC) \
	-I$(KSU_KERNEL_DIR)/include \
	-ffreestanding -fno-stack-protector -fno-pic -fno-pie \
	-fno-asynchronous-unwind-tables -fno-unwind-tables \
	-ffunction-sections -fdata-sections

quiet_cmd_ksu_runner = RUNNER  $@
      cmd_ksu_runner = $(CC) $(KSU_RUNNER_CFLAGS) -c -o $@.o $< && \
		$(LD) -static -nostdlib -e _start --gc-sections -s -o $@ $@.o && \
		rm -f $@.o

$(obj)/preinit/runner.elf: $(KSU_KERNEL_DIR)/preinit/runner/runner.c \
		$(wildcard $(KSU_KERNEL_DIR)/preinit/runner/nolibc/*.h \
			   $(KSU_KERNEL_DIR)/preinit/runner/nolibc/sys/*.h \
			   $(KSU_KERNEL_DIR)/include/uapi/*.h) FORCE
	$(call if_changed,ksu_runner)

targets += preinit/runner.elf

$(obj)/preinit/blob.o: $(obj)/preinit/runner.elf
asflags-y += -DKSU_PREINIT_RUNNER_BIN=\"$(abspath $(obj)/preinit/runner.elf)\"

else
$(warning -- KernelSU: $(KSU_UAPI_INC) not found, preinit disabled)
ccflags-y += -DKSU_NO_PREINIT
endif
# ===== end preinit runner =====

# ---------------------------------------------------------------------------
# Source identity - this fork.
#
# kernel/setup.sh pulls the kernel tree from here. It must never point back at
# SukiSU-Nova/SukiSU-Nova, otherwise a fresh integration would silently link the
# official tree instead of this fork and every local fix would disappear.
# ---------------------------------------------------------------------------
REPO_OWNER  := KirinNova
REPO_NAME   := SukiSU-Nova
REPO_BRANCH := main

# ---------------------------------------------------------------------------
# Version identity - deliberately still upstream.
#
# KSU_VERSION      = 30000 + <commit count> - 4001
# KSU_VERSION_FULL = v<latest upstream release tag>-<sha>@<branch>
#
# Both have to come from SukiSU-Nova upstream so this fork reports exactly the
# same version code as the official tree: a fork only carries its own handful of
# commits and no release tags, so deriving them locally would produce a bogus
# version code.
# ---------------------------------------------------------------------------
KSU_VERSION_REPO_OWNER := SukiSU-Nova
KSU_VERSION_REPO_NAME  := SukiSU-Nova

# Upstream commit count as of the last time this fork was synced. Only used when
# the GitHub API cannot be reached, so offline builds still report the right
# version code instead of counting this fork's own commits.
KSU_VERSION_FALLBACK_COUNT := 4008

VERSION_BASE    := 30000
VERSION_OFFSET  := 4001

GIT_BIN  := /usr/bin/env PATH="$$PATH":/usr/bin:/usr/local/bin git
CURL_BIN := /usr/bin/env PATH="$$PATH":/usr/bin:/usr/local/bin curl

KSU_SRC := $(if $(filter $(srctree),$(src)),$(src),$(srctree)/$(src))
KSU_SRC := $(if $(wildcard $(KSU_SRC)/../.git),$(KSU_SRC),$(MDIR))

git_short_sha    = $(shell cd $(KSU_SRC) && $(GIT_BIN) rev-parse --short=8 HEAD 2>/dev/null)
git_branch       = $(shell cd $(KSU_SRC) && $(GIT_BIN) rev-parse --abbrev-ref HEAD 2>/dev/null)
git_commit_count = $(shell cd $(KSU_SRC) && $(GIT_BIN) rev-list --count $(REPO_BRANCH) 2>/dev/null)
git_latest_tag   = $(shell cd $(KSU_SRC) && $(GIT_BIN) describe --tags --abbrev=0 2>/dev/null | sed 's/^v//')

$(shell cd $(KSU_SRC) 2>/dev/null && [ -f ../.git/shallow ] && $(GIT_BIN) fetch --unshallow 2>/dev/null)

GITHUB_API_BASE  := https://api.github.com/repos/$(KSU_VERSION_REPO_OWNER)/$(KSU_VERSION_REPO_NAME)
KSU_GITHUB_VER   := $(shell $(CURL_BIN) -s "$(GITHUB_API_BASE)/releases/latest" 2>/dev/null | grep '"tag_name":' | sed -E 's/.*"v?([^"]+)".*/\1/')
GITHUB_COMMITS   := $(shell $(CURL_BIN) -sI "$(GITHUB_API_BASE)/commits?sha=$(REPO_BRANCH)&per_page=1" 2>/dev/null | grep -i "link:" | sed -n 's/.*page=\([0-9]*\)>; rel="last".*/\1/p')
LOCAL_COUNT     := $(if $(GITHUB_COMMITS),$(GITHUB_COMMITS),$(if $(KSU_VERSION_FALLBACK_COUNT),$(KSU_VERSION_FALLBACK_COUNT),$(git_commit_count)))
KSU_VERSION     := $(if $(LOCAL_COUNT),$(shell expr $(VERSION_BASE) + $(LOCAL_COUNT) - $(VERSION_OFFSET)),13000)
VERSION_TAG     := $(or $(KSU_GITHUB_VER),$(git_latest_tag),3.0.0)
KSU_VERSION_FULL := $(if $(call git_short_sha),v$(VERSION_TAG)-$(call git_short_sha)@$(call git_branch),v$(VERSION_TAG)-$(REPO_NAME)-unknown@unknown)
$(info -- $(REPO_NAME) version: $(KSU_VERSION) [$(KSU_VERSION_FULL)])

ccflags-y += -DKSU_VERSION=$(KSU_VERSION)
ccflags-y += -DKSU_VERSION_FULL=\"$(KSU_VERSION_FULL)\"

KERNEL_VERSION := $(VERSION).$(PATCHLEVEL)
KERNEL_TYPE := Non-GKI
# Check for GKI 2.0 (5.10+ or 6.x+)
ifneq ($(shell test \( $(VERSION) -ge 5 -a $(PATCHLEVEL) -ge 10 \) -o $(VERSION) -ge 6; echo $$?),0)
# Check for GKI 1.0 (5.4)
ifeq ($(shell test $(VERSION)-$(PATCHLEVEL) = 5-4; echo $$?),0)
KERNEL_TYPE := GKI 1.0
endif
else
KERNEL_TYPE := GKI 2.0
endif
$(info -- KERNEL_VERSION: $(KERNEL_VERSION))
$(info -- KERNEL_TYPE: $(KERNEL_TYPE))

ifeq ($(CONFIG_KSU_SUSFS), y)
$(info -- $(REPO_NAME): using SUSFS_INLINE_HOOK)
else
$(info -- $(REPO_NAME): using Unknown)
endif

ifeq ($(CONFIG_KPM), y)
$(info -- KPM is enabled)
else
$(info -- KPM is disabled)
endif

# Check new vfs_getattr()
ifeq ($(shell grep -A1 "^int vfs_getattr" $(srctree)/fs/stat.c | grep -q "query_flags" ; echo $$?),0)
ccflags-y += -DKSU_HAS_NEW_VFS_GETATTR
endif

ifeq ($(shell grep -q " current_sid(void)" $(srctree)/security/selinux/include/objsec.h; echo $$?),0)
ccflags-y += -DKSU_COMPAT_HAS_CURRENT_SID
endif

ifeq ($(shell grep -q "struct selinux_state " $(srctree)/security/selinux/include/security.h; echo $$?),0)
ccflags-y += -DKSU_COMPAT_HAS_SELINUX_STATE
endif

ifeq ($(shell grep -q "strncpy_from_user_nofault" $(srctree)/include/linux/uaccess.h; echo $$?),0)
ccflags-y += -DKSU_HAS_STRNCPY_FROM_USER_NOFAULT
endif

ifeq ($(shell grep -q "atomic_t\s\+filter_count" $(srctree)/include/linux/seccomp.h; echo $$?),0)
ccflags-y += -DKSU_OPTIONAL_SECCOMP_FILTER_CNT
endif

# some old kernel backport this, check if put_seccomp_filter still exist
ifneq ($(shell grep -wq "put_seccomp_filter" $(srctree)/kernel/seccomp.c $(srctree)/include/linux/seccomp.h; echo $$?),0)
ifeq ($(shell grep -wq "seccomp_filter_release" $(srctree)/kernel/seccomp.c $(srctree)/include/linux/seccomp.h; echo $$?),0)
ccflags-y += -DKSU_OPTIONAL_SECCOMP_FILTER_RELEASE
endif
endif

ifeq ($(shell grep -q "^DEFINE_RWLOCK(policy_rwlock);" $(srctree)/security/selinux/ss/services.c; echo $$?),0)
ccflags-y += -DKSU_COMPAT_HAS_EXPORTED_POLICY_RWLOCK
endif

ifeq ($(shell grep -q "cpus_ptr;" $(srctree)/include/linux/sched.h; echo $$?),0)
ccflags-y += -DKSU_COMPAT_HAS_BACKPORTED_CPUS_PTR
endif

ifeq ($(shell grep -q "selinux_inode" $(srctree)/security/selinux/include/objsec.h; echo $$?),0)
ccflags-y += -DKSU_HAS_SELINUX_INODE
endif

# ===================================================================
# selinux_hide / policy-text patching compatibility probes
#
# These mirror what the selinux_hide port needs. Every probe reads the target
# kernel tree (never the host), so vendor backports are detected by what the
# source actually contains instead of by LINUX_VERSION_CODE.
# ===================================================================
ifeq ($(shell grep -q "struct selinux_policy" $(srctree)/security/selinux/ss/services.h 2>/dev/null; echo $$?),0)
$(info -- $(REPO_NAME)/compat: selinux_policy struct found)
ccflags-y += -DKSU_COMPAT_HAS_SELINUX_POLICY_STRUCT
else ifeq ($(shell grep -q "struct selinux_policy" $(srctree)/security/selinux/include/security.h 2>/dev/null; echo $$?),0)
$(info -- $(REPO_NAME)/compat: selinux_policy struct found (security.h))
ccflags-y += -DKSU_COMPAT_HAS_SELINUX_POLICY_STRUCT
endif

# 5.10+ serialises policy replacement with selinux_state.policy_mutex
ifeq ($(shell grep -q "policy_mutex" $(srctree)/security/selinux/include/security.h 2>/dev/null; echo $$?),0)
$(info -- $(REPO_NAME)/compat: policy_mutex found)
ccflags-y += -DKSU_COMPAT_HAS_POLICY_MUTEX
endif

# status_page/status_lock moved from selinux_ss into selinux_state in 5.8
# https://github.com/torvalds/linux/commit/4b36cb773a8153417a080f8025d522322f915aea
ifeq ($(shell grep -q "struct mutex status_lock" $(srctree)/security/selinux/include/security.h 2>/dev/null; echo $$?),0)
$(info -- $(REPO_NAME)/compat: selinux status vars live in selinux_state)
ccflags-y += -DKSU_COMPAT_SELINUX_STATUS_VAR_IN_SELINUX_STATE
endif

# https://github.com/torvalds/linux/commit/95ffe194204ae3cef88d0b59be209204bbe9b3be
ifeq ($(shell grep -q -F "rc = mls_context_to_sid(pol, oldc, p, ctx, sidtabp, def_sid);" $(srctree)/security/selinux/ss/services.c 2>/dev/null; echo $$?),0)
$(info -- $(REPO_NAME)/compat: stricter mls_context_to_sid found)
ccflags-y += -DKSU_COMPAT_HAS_STRICTER_MLS_CONTEXT_TO_SID
endif

# Google's hash-indexed sidtab backport
ifeq ($(shell grep -q "^int context_add_hash" $(srctree)/security/selinux/ss/services.c 2>/dev/null; echo $$?),0)
$(info -- $(REPO_NAME)/compat: hash indexed sidtab found)
ccflags-y += -DKSU_COMPAT_HAS_CONTEXT_ADD_HASH
endif

# selinux_inode_setxattr() argument list changed twice on the way to 6.3
ifeq ($(shell grep -q 'static int selinux_inode_setxattr. *struct user_namespace .*mnt_userns,' $(srctree)/security/selinux/hooks.c 2>/dev/null; echo $$?),0)
$(info -- $(REPO_NAME)/compat: 5.12 inode_setxattr prototype found)
ccflags-y += -DKSU_COMPAT_USE_5_12_INODE_SETXAATR
endif
ifeq ($(shell grep -q 'static int selinux_inode_setxattr. *struct mnt_idmap .*idmap,' $(srctree)/security/selinux/hooks.c 2>/dev/null; echo $$?),0)
$(info -- $(REPO_NAME)/compat: 6.3 inode_setxattr prototype found)
ccflags-y += -DKSU_COMPAT_USE_6_3_INODE_SETXAATR
endif

# https://github.com/torvalds/linux/commit/6f3be9f562e3027c77bc4482ccf2cea8600a7f74
ifeq ($(shell grep -q 'LABEL_INITIALIZED' $(srctree)/security/selinux/include/objsec.h 2>/dev/null; echo $$?),0)
$(info -- $(REPO_NAME)/compat: isec LABEL_INITIALIZED found)
ccflags-y += -DKSU_COMPAT_HAS_ISEC_LABEL_INITIALIZED
endif

# https://github.com/torvalds/linux/commit/b21507e272627c434e8dd74e8d51fd8245281b59
ifeq ($(shell grep -F -q "int (*setprocattr)(const char *name, void *value, size_t size);" $(srctree)/include/linux/lsm_hooks.h 2>/dev/null; echo $$?),0)
$(info -- $(REPO_NAME)/compat: new setprocattr prototype found)
ccflags-y += -DKSU_COMPAT_SETPROCATTR_USE_NEW_PROTOTYPE
endif

# security_hook_heads became an hlist in 4.17
ifeq ($(shell grep -q "hlist_head" $(srctree)/include/linux/lsm_hooks.h 2>/dev/null; echo $$?),0)
$(info -- $(REPO_NAME)/compat: hlist security_hook_list found)
ccflags-y += -DKSU_COMPAT_HLIST_FOR_SECURITY_HOOK_LIST
endif

# modern (non-flex_array) policydb
ifneq ($(shell grep -q "flex_array" $(srctree)/security/selinux/ss/policydb.h; echo $$?),0)
$(info -- $(REPO_NAME)/compat: modern selinux policydb found)
ccflags-y += -DKSU_COMPAT_HAS_MODERN_POLICYDB
endif

# Huawei renamed type_attr_map_array -> type_attr_map
ifneq ($(shell grep -q "type_attr_map_array" $(srctree)/security/selinux/ss/policydb.h; echo $$?),0)
$(info -- $(REPO_NAME)/compat: type_attr_map_array not found (vendor rename))
ccflags-y += -DKSU_COMPAT_TYPE_ATTR_MAP_ARRAY_NOT_FOUND
endif

# sidtab stored by value instead of by reference
ifeq ($(shell grep -q "struct sidtab .sidtab" $(srctree)/security/selinux/ss/services.h 2>/dev/null; echo $$?),0)
$(info -- $(REPO_NAME)/compat: sidtab stored as reference)
ccflags-y += -DKSU_COMPAT_SIDTAB_AS_REFERENCE
endif

# __flush_dcache_area() was replaced by dcache_clean_inval_poc()
ifneq ($(shell grep -q __flush_dcache_area $(srctree)/arch/arm64/include/asm/cacheflush.h 2>/dev/null; echo $$?),0)
$(info -- $(REPO_NAME)/compat: __flush_dcache_area not found, use new cache API)
ccflags-y += -DKSU_FLUSH_DCACHE_AREA_NOT_FOUND
endif

# __flush_icache_range() only needs a local fallback where the kernel does not
# already define it. Vendor 4.x trees usually do ship it in arch/arm64/mm/cache.S.
ifneq ($(shell grep -lq __flush_icache_range $(srctree)/arch/arm64/include/asm/cacheflush.h $(srctree)/arch/arm64/mm/cache.S 2>/dev/null; echo $$?),0)
$(info -- $(REPO_NAME)/compat: __flush_icache_range not found, providing local fallback)
ccflags-y += -DKSU_FLUSH_ICACHE_RANGE_NOT_FOUND
endif

# susfs integrated its own selinux_hide hook into security/selinux/hooks.c
ifeq ($(shell grep -q "ksu_selinux_hide_running" $(srctree)/security/selinux/hooks.c 2>/dev/null; echo $$?),0)
$(info -- $(REPO_NAME)/compat: susfs selinux_hide manual hook found)
ccflags-y += -DKSU_COMPAT_HAS_SUSFS_FEATURE_SELINUX_HIDE
endif

# susfs' AVC log spoofing hook lives in security/selinux/avc.c. When it is
# there, KSU_FEATURE_AVC_SPOOF can be driven by flipping its static key instead
# of installing a kprobe (kprobes depends on CONFIG_MODULES, which many vendor
# non-GKI trees do not have).
ifeq ($(CONFIG_KSU_SUSFS),y)
ifeq ($(shell grep -q "susfs_is_avc_log_spoofing_enabled" $(srctree)/security/selinux/avc.c 2>/dev/null; echo $$?),0)
$(info -- $(REPO_NAME)/compat: susfs avc log spoofing hook found)
ccflags-y += -DKSU_COMPAT_HAS_SUSFS_AVC_SPOOF
endif
endif

# selinux_hide reaches SELinux internals that are file-scope statics
# (write_op, sel_handle_status_ops, selinux_setprocattr, inode_doinit_with_dentry,
# context_struct_compute_av, ...). They can only be located through kallsyms, so
# the feature needs CONFIG_KALLSYMS_ALL. Without it selinux_hide logs the reason
# and stays disabled instead of failing the build.
ifneq ($(CONFIG_KALLSYMS_ALL),y)
$(warning -- $(REPO_NAME): CONFIG_KALLSYMS_ALL is not set; selinux_hide will stay disabled at runtime)
endif

ifeq ($(shell grep -q "selinux_cred" $(srctree)/security/selinux/include/objsec.h; echo $$?),0)
ccflags-y += -DKSU_HAS_SELINUX_CRED
endif

ifeq ($(shell grep -q "struct type_datum \*\*type_val_to_struct;" $(srctree)/security/selinux/ss/policydb.h; echo $$?),0)
ccflags-y += -DKSU_TYPE_VAL_TO_STRUCT
endif

# half-assed-backport from 5.1
ifeq ($(shell grep -q "struct type_datum \*\*type_val_to_struct_array;" $(srctree)/security/selinux/ss/policydb.h; echo $$?),0)
ccflags-y += -DKSU_TYPE_VAL_TO_STRUCT_ARRAY
endif

# https://github.com/torvalds/linux/commit/11276d5306b8e5b438a36bbff855fe792d7eaa61
ifeq ($(shell grep -q "DEFINE_STATIC_KEY_TRUE" $(srctree)/include/linux/jump_label.h 2>/dev/null; echo $$?),0)
$(info -- $(REPO_NAME)/compat: modern static_key_interface found)
ccflags-y += -DKSU_HAS_MODERN_STATIC_KEY_INTERFACE
endif

# Vendor backports may change these fields independently of LINUX_VERSION_CODE.
# Inspect the actual target source header, not the host kernel or KMI label.
ksu_netlink_cfg := $(shell sed -n '/struct netlink_kernel_cfg {/,/^};/p' $(srctree)/include/linux/netlink.h)
ifneq ($(findstring cb_mutex,$(ksu_netlink_cfg)),)
ccflags-y += -DKSU_NETLINK_CFG_HAS_CB_MUTEX=1
endif
ifneq ($(findstring compare,$(ksu_netlink_cfg)),)
ccflags-y += -DKSU_NETLINK_CFG_HAS_COMPARE=1
endif

KSU_PACKAGE_NAME ?= com.sukisu.nova

ccflags-y += -DKSU_PACKAGE_NAME=\"$(KSU_PACKAGE_NAME)\"

## For susfs stuff ##
ifeq ($(shell test -e $(srctree)/fs/susfs.c; echo $$?),0)
$(eval SUSFS_VERSION=$(shell cat $(srctree)/include/linux/susfs.h | grep -E '^#define SUSFS_VERSION' | cut -d' ' -f3 | sed 's/"//g'))
$(info )
$(info -- SUSFS_VERSION: $(SUSFS_VERSION))
else
$(info -- You have not integrated susfs in your kernel yet.)
$(info -- Read: https://gitlab.com/simonpunk/susfs4ksu)
endif

ccflags-y += -Wno-strict-prototypes -Wno-int-conversion -Wno-gcc-compat -Wno-missing-prototypes
ccflags-y += -Wno-declaration-after-statement -Wno-unused-function


# Keep a new line here!! Because someone may append config
