/* SPDX-License-Identifier: GPL-3.0-or-later. Windows only: fnmatch for DOS patterns (* and ?), any case. */
#pragma once
#define FNM_CASEFOLD 1
int fnmatch(const char *pattern, const char *name, int flags);
