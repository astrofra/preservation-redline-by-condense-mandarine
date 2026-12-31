/* Modified for Red Line, 2026-12-31. Omit unused visibility cache. */
/*
jfyeNG - a Newtek LightWave scene player
Copyright (C) 1998-2003  Arnaud STORQ a.k.a. No Recess/CONDENSE (norecess@planet-d.net)

This program is free software; you can redistribute it and/or
modify it under the terms of the GNU General Public License
as published by the Free Software Foundation; either version 2
of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; if not, write to the Free Software
Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.
*/
/******************************************************************************
 * lwodraw.h - LWO Object Drawer                                              *
 ******************************************************************************
 * Project      : jfyeNG                                                      *
 * Author       : Arnaud Storq (norecess@planet-d.net)                        *
 ******************************************************************************/
#ifndef _LWO_DRAW_
#define _LWO_DRAW_

/*---------------------------------------------------------------------------- ENUM */
typedef enum
{
    RenderOpacity,
    RenderTransparency,
    RenderEnvmap
} RenderType;

/*---------------------------------------------------------------------------- GLOBAL FUNCTIONS */
RESULT LwoApplyTransf(Trans *trans, const FLOAT32 sizeCoef);
RESULT LwoEnable(Lwo *lwo, Pass pass);

FLOAT32 LwoTransfNormCoef(FLOAT32 value);

/*---------------------------------------------------------------------------- END OF DECLARATION */
#endif /* _LWO_DRAW_ */
