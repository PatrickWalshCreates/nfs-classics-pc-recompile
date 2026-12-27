/* SPDX-License-Identifier: GPL-3.0-or-later
 * NFS4: the steady chase cameras (steady.c), called by the race picture (fps60.c). */
#ifndef NFS4_STEADY_H
#define NFS4_STEADY_H
void nfs4_steady_begin(void);   /* before a race picture */
void nfs4_steady_view(void);    /* D_VIEW is set for a view's 3D part: smooth it */
void nfs4_steady_end(void);     /* after the picture: the game's own view back */
#endif
