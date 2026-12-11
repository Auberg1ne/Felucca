/* SPDX-License-Identifier: GPL-3.0-only */
/* Unmodified legacy recovery assertions, using the single-object host XIP
 * representation from tests/u43_xip instead of out-of-array addressing. */
#include "sample_delete_test.c"
static const uint8_t *u43_sample_base(void){return nor;}
