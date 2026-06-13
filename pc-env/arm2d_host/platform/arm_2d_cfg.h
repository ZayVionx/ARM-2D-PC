#ifndef __ARM_2D_USER_CFG_H__
#define __ARM_2D_USER_CFG_H__

#if defined(_RTE_)
#   include "RTE_Components.h"
#endif

#define __ARM_2D_HAS_ASYNC__                  0

#define __GLCD_CFG_COLOUR_DEPTH__             16
#define __GLCD_CFG_SCEEN_WIDTH__              320
#define __GLCD_CFG_SCEEN_HEIGHT__             240

#define __DISP0_CFG_NANO_ONLY__               0
#define __DISP0_CFG_NAVIGATION_LAYER_MODE__   0
#define __DISP0_CFG_DISABLE_DEFAULT_SCENE__   1
#define __DISP0_CFG_VIRTUAL_RESOURCE_HELPER__ 0

#endif