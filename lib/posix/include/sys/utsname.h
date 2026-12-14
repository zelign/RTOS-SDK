/* SPDX-License-Identifier: MIT */
#ifndef SDK_SYS_UTSNAME_H
#define SDK_SYS_UTSNAME_H

#ifdef __cplusplus
extern "C" {
#endif

struct utsname {
	char sysname[32];
	char nodename[32];
	char release[24];
	char version[32];
	char machine[32];
};

int uname(struct utsname *name);

#ifdef __cplusplus
}
#endif
#endif
