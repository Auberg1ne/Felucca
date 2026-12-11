/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
/* Host-only flat XIP model: both factory bytes and user extents occupy one
 * backing object. Reuse the qualified generated assets, never modify them.
 * This fixes the inherited fixture's out-of-object rebase instead of disabling
 * any sanitizer. The production header/include paths remain unchanged. */
#include_next "felucca_samples.h"
static const uint8_t *const u43_factory_data = SMP_DATA;
static const uint32_t u43_factory_size = sizeof SMP_DATA;
static const uint8_t *u43_sample_base(void);
#define SMP_DATA (u43_sample_base())
