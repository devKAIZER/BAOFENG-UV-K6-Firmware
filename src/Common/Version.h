#ifndef BUILD_INFO_H
#define BUILD_INFO_H

/*
 * Firmware version.
 *
 * The Makefile is the source of truth. It passes the version to the
 * compiler as FW_VERSION, and the firmware name uses the same value.
 * Build with the Makefile (make VERSION=v1.2.3) to change it.
 *
 * PlatformIO does not pass FW_VERSION (see platformio.ini), so it uses
 * the default below. Keep it in sync with VERSION in the Makefile.
 */
#ifndef FW_VERSION
#define FW_VERSION "v1.0.0"
#endif

#ifndef GIT_HASH
#define GIT_HASH "unknown"
#endif

#define BUILD_NUMBER FW_VERSION
#define BUILD_AUTHOR "KAI"
#define BUILD_ORIGIN "BFUVK6"

#endif
