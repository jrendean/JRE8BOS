#ifndef FS_WORKSPACE_H
#define FS_WORKSPACE_H

#include "memory_control.h"

#if defined(JRE8BOS_SYSTEM) && defined(_Z80)
#define fs_mount_workspace_enter() memory_bank_os_workspace_map()
#define fs_mount_workspace_leave() memory_bank_flat()
#else
#define fs_mount_workspace_enter()
#define fs_mount_workspace_leave()
#endif

#endif
