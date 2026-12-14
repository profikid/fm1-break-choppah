/* SPDX-License-Identifier: MPL-2.0 */
/* The FM-1 pi32v2 toolchain ships without the hosted C headers. The firmware
 * runtime provides memset; this declaration lets freestanding SDK units use it. */
#ifndef CHOPPAH_FM1_STRING_H
#define CHOPPAH_FM1_STRING_H
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
void *memset(void *destination, int value, size_t count);
#ifdef __cplusplus
}
#endif
#endif
