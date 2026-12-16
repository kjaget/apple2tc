/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

/// \file
/// What state.c needs from the host's file-scope state in a2host.c.

#pragma once

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/// The primary or the alternate image path of drive 0/1, or NULL.
const char *a2host_state_disk_path(int drive, bool alternate);
/// The path of the image the drive last mounted, or NULL.
const char *a2host_state_disk_mounted_path(int drive);
/// Whether the alternate image is the one in the drive.
bool a2host_state_disk_alternate_active(int drive);
/// Mount the primary or alternate image in the drive and record which.
bool a2host_state_mount(int drive, bool alternate);
/// True while a key held back by --record-keys is pending.
bool a2host_state_keys_held(void);
/// The cycle count of the last --key-file delivery.
unsigned a2host_state_last_drain_cycles(void);
/// Frame and key bookkeeping after a state was loaded.
void a2host_state_resume(unsigned last_drain_cycles);

#ifdef __cplusplus
}
#endif
