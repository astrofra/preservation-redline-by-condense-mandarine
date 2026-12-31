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
#include <config.h>
/******************************************************************************
 * lwsdrawcam.c - LWS Scene Camera Manager                                    *
 ******************************************************************************
 * Project      : jfyeNG                                                      *
 * Author       : Arnaud Storq (norecess@planet-d.net)                        *
 ******************************************************************************/
#include "platform/renderer/matrix.h"
#include "platform/renderer/lwsdrawcam.h"

/*---------------------------------------------------------------------------- ENABLE */
RESULT
CamEnable(Cam *cam)
{
    if (cam==NULL)
    {
        return ERR_INVALID_PTR;
    }

    MatrixRotate(-cam->rotZ, 0.0f, 0.0f, 1.0f);
    MatrixRotate(cam->rotX, 1.0f, 0.0f, 0.0f);
    MatrixRotate(cam->rotY, 0.0f, 1.0f, 0.0f);

    MatrixTranslate(-cam->transX, -cam->transY, cam->transZ);

    return OK;
}

/*---------------------------------------------------------------------------- DISABLE */
RESULT
CamDisable(Cam *cam)
{
    if (cam==NULL)
    {
        return ERR_INVALID_PTR;
    }

    return OK;
}
