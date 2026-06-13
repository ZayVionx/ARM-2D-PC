/*
 * Copyright (c) 2009-2024 Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Licensed under the Apache License, Version 2.0 (the License); you may
 * not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an AS IS BASIS, WITHOUT
 * WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

/*============================ INCLUDES ======================================*/

#define __USER_SCENE_SETTINGS_IMPLEMENT__
#include "arm_2d_scene_settings.h"

#if defined(RTE_Acceleration_Arm_2D_Helper_PFB)

#include <stdlib.h>
#include <string.h>

#if defined(__clang__)
#   pragma clang diagnostic push
#   pragma clang diagnostic ignored "-Wunknown-warning-option"
#   pragma clang diagnostic ignored "-Wreserved-identifier"
#   pragma clang diagnostic ignored "-Wsign-conversion"
#   pragma clang diagnostic ignored "-Wpadded"
#   pragma clang diagnostic ignored "-Wcast-qual"
#   pragma clang diagnostic ignored "-Wcast-align"
#   pragma clang diagnostic ignored "-Wmissing-field-initializers"
#   pragma clang diagnostic ignored "-Wgnu-zero-variadic-macro-arguments"
#   pragma clang diagnostic ignored "-Wmissing-prototypes"
#   pragma clang diagnostic ignored "-Wunused-variable"
#   pragma clang diagnostic ignored "-Wgnu-statement-expression"
#   pragma clang diagnostic ignored "-Wdeclaration-after-statement"
#   pragma clang diagnostic ignored "-Wunused-function"
#   pragma clang diagnostic ignored "-Wmissing-declarations"
#   pragma clang diagnostic ignored "-Wimplicit-int-conversion" 
#elif __IS_COMPILER_ARM_COMPILER_5__
#   pragma diag_suppress 64,177
#elif __IS_COMPILER_IAR__
#   pragma diag_suppress=Pa089,Pe188,Pe177,Pe174
#elif __IS_COMPILER_GCC__
#   pragma GCC diagnostic push
#   pragma GCC diagnostic ignored "-Wformat="
#   pragma GCC diagnostic ignored "-Wpedantic"
#   pragma GCC diagnostic ignored "-Wunused-function"
#   pragma GCC diagnostic ignored "-Wunused-variable"
#   pragma GCC diagnostic ignored "-Wincompatible-pointer-types"
#endif

/*============================ MACROS ========================================*/

#if __GLCD_CFG_COLOUR_DEPTH__ == 8

#   define c_tileCMSISLogo          c_tileCMSISLogoGRAY8

#elif __GLCD_CFG_COLOUR_DEPTH__ == 16

#   define c_tileCMSISLogo          c_tileCMSISLogoRGB565

#elif __GLCD_CFG_COLOUR_DEPTH__ == 32

#   define c_tileCMSISLogo          c_tileCMSISLogoCCCA8888
#else
#   error Unsupported colour depth!
#endif

#if __USER_SCENE_SETTINGS_USE_LMSK__
#   define CMSIS_LOGO_MASK          ARM_LMSK_TILE(SETTINGS_LMSK_CMSIS)
#else
#   define CMSIS_LOGO_MASK          c_tileCMSISLogoMask
#endif

/*============================ MACROFIED FUNCTIONS ===========================*/
#undef this
#define this (*ptThis)

#define SETTINGS_DEMO_AUTO_FOCUS       1

#define SETTINGS_ITEM_COUNT            10
#define SETTINGS_VISIBLE_ROWS          4
#define SETTINGS_PANEL_MARGIN          4
#define SETTINGS_DIVIDER_SIZE          3
#define SETTINGS_SCROLL_MS             220

#define SETTINGS_COLOUR_SCREEN         __RGB(35, 40, 44)
#define SETTINGS_COLOUR_PANEL          __RGB(81, 94, 116)
#define SETTINGS_COLOUR_HEADER         __RGB(43, 52, 68)
#define SETTINGS_COLOUR_LEFT_BG        __RGB(81, 94, 116)
#define SETTINGS_COLOUR_RIGHT_BG       __RGB(43, 52, 68)
#define SETTINGS_COLOUR_FOCUS          __RGB(48, 138, 226)
#define SETTINGS_COLOUR_LINE           GLCD_COLOR_BLACK
#define SETTINGS_COLOUR_TEXT           GLCD_COLOR_WHITE
/*============================ TYPES =========================================*/
typedef enum {
    KEY_UP    = 0,
    KEY_DOWN  = 1,
    KEY_ENTER = 2,
    KEY_ESC   = 3,
    KEY_MAX,
} Key_Id_t;

typedef struct{
    uint8_t chTopIndex  ;
    uint8_t chFocusIndex;

    int16_t iScrollOffset;
    int16_t iScrollStartOffset;
    int16_t iScrollTargetOffset;
    int64_t lScrollTimestamp;
    bool bScrollActive;
} Left_List_Id_t;

typedef struct {
    arm_2d_region_t tPanel    ;
    arm_2d_region_t tHeader   ;
    arm_2d_region_t tBody     ;
    arm_2d_region_t tLeft     ;
    arm_2d_region_t tRight    ;
    int16_t         iRowHeight;
} settings_layout_t;

/*============================ GLOBAL VARIABLES ==============================*/
/*============================ PROTOTYPES ====================================*/
/*============================ LOCAL VARIABLES ===============================*/
static Left_List_Id_t s_tSettingsPage;

/*! define dirty regions */
IMPL_ARM_2D_REGION_LIST(s_tDirtyRegions, static)

    /* a dirty region to be specified at runtime*/
    ADD_REGION_TO_LIST(s_tDirtyRegions,
        0  /* initialize at runtime later */
    ),
    
    /* add the last region:
        * it is the top left corner for text display 
        */
    ADD_LAST_REGION_TO_LIST(s_tDirtyRegions,
        .tLocation = {
            .iX = 0,
            .iY = 0,
        },
        .tSize = {
            .iWidth = 0,
            .iHeight = 8,
        },
    ),

END_IMPL_ARM_2D_REGION_LIST(s_tDirtyRegions)

static int16_t __settings_clamp_i16(int16_t iValue, int16_t iMin, int16_t iMax)
{
    if (iValue < iMin) {
        return iMin;
    }
    if (iValue > iMax) {
        return iMax;
    }
    return iValue;
}

static arm_2d_region_t __settings_text_region(arm_2d_region_t tRegion,
                                              float fScale)
{
    int16_t iTextHeight = (int16_t)(8.0f * fScale);
    int16_t iOffset = (tRegion.tSize.iHeight - iTextHeight) >> 1;

    if (iOffset > 0) {
        tRegion.tLocation.iY += iOffset;
        tRegion.tSize.iHeight -= iOffset;
    }

    return tRegion;
}

static void __settings_fill_colour(const arm_2d_tile_t *ptTile,
                                   const arm_2d_region_t *ptRegion,
                                   uint32_t wColour)
{
    arm_2d_fill_colour(ptTile, ptRegion, wColour);
    ARM_2D_OP_WAIT_ASYNC();
}

static void __settings_draw_text(const arm_2d_tile_t *ptTile,
                                 arm_2d_region_t *ptRegion,
                                 uint32_t wForeground,
                                 uint32_t wBackground,
                                 float fScale,
                                 uint16_t hwColumn,
                                 const char *pchText)
{
    arm_lcd_text_set_target_framebuffer(ptTile);
    arm_lcd_text_set_font(&ARM_2D_FONT_6x8.use_as__arm_2d_font_t);
    arm_lcd_text_set_scale(fScale);
    arm_lcd_text_set_draw_region(ptRegion);
    arm_lcd_text_set_colour(wForeground, wBackground);
    arm_lcd_text_location(0, hwColumn);
    arm_lcd_puts(pchText);

    arm_lcd_text_set_draw_region(NULL);
    arm_lcd_text_set_scale(1.0f);
}

static void __settings_make_layout(const arm_2d_region_t *ptCanvas,
                                   settings_layout_t *ptLayout)
{
    int16_t iMargin = SETTINGS_PANEL_MARGIN;
    int16_t iDivider = SETTINGS_DIVIDER_SIZE;

    int16_t iPanelWidth = ptCanvas->tSize.iWidth - (iMargin << 1);
    int16_t iPanelHeight = ptCanvas->tSize.iHeight - (iMargin << 1);
    int16_t iHeaderHeight = __settings_clamp_i16(iPanelHeight / 5, 34, 58);
    int16_t iLeftWidth;

    if (iPanelWidth < 1) {
        iPanelWidth = 1;
    }
    if (iPanelHeight < 1) {
        iPanelHeight = 1;
    }

    ptLayout->tPanel = (arm_2d_region_t) {
        .tLocation = { .iX = iMargin, .iY = iMargin },
        .tSize = { .iWidth = iPanelWidth, .iHeight = iPanelHeight },
    };

    if (iHeaderHeight > (iPanelHeight - iDivider - SETTINGS_VISIBLE_ROWS)) {
        iHeaderHeight = iPanelHeight >> 2;
    }

    ptLayout->tHeader = ptLayout->tPanel;
    ptLayout->tHeader.tSize.iHeight = iHeaderHeight;

    ptLayout->tBody = ptLayout->tPanel;
    ptLayout->tBody.tLocation.iY += iHeaderHeight + iDivider;
    ptLayout->tBody.tSize.iHeight -= iHeaderHeight + iDivider;

    ptLayout->iRowHeight = ptLayout->tBody.tSize.iHeight / SETTINGS_VISIBLE_ROWS;
    if (ptLayout->iRowHeight < 1) {
        ptLayout->iRowHeight = 1;
    }

    ptLayout->tBody.tSize.iHeight = ptLayout->iRowHeight * SETTINGS_VISIBLE_ROWS;

    iLeftWidth = (ptLayout->tPanel.tSize.iWidth * 44) / 100;

    ptLayout->tLeft = ptLayout->tBody;
    ptLayout->tLeft.tSize.iWidth = iLeftWidth;

    ptLayout->tRight = ptLayout->tBody;
    ptLayout->tRight.tLocation.iX += iLeftWidth + iDivider;
    ptLayout->tRight.tSize.iWidth -= iLeftWidth + iDivider;

    if (ptLayout->tRight.tSize.iWidth < 1) {
        ptLayout->tRight.tSize.iWidth = 1;
    }
}

static void settings_page_init(Left_List_Id_t *ptThis)
{
    memset(ptThis, 0, sizeof(Left_List_Id_t));
}

static void settings_page_make_focus_visible(Left_List_Id_t *ptThis)
{
    uint8_t chMaxTop = SETTINGS_ITEM_COUNT - SETTINGS_VISIBLE_ROWS;

    if (ptThis->chFocusIndex < ptThis->chTopIndex) 
    {
        ptThis->chTopIndex = ptThis->chFocusIndex;
    } 
    else if (ptThis->chFocusIndex >= ptThis->chTopIndex + SETTINGS_VISIBLE_ROWS) 
    {
        ptThis->chTopIndex = ptThis->chFocusIndex - SETTINGS_VISIBLE_ROWS + 1;
    }

    if (ptThis->chTopIndex > chMaxTop) 
    {
        ptThis->chTopIndex = chMaxTop;
    }
}

static void settings_page_move_focus(Left_List_Id_t *ptThis, int_fast8_t iSteps)
{
    int16_t iFocus = ptThis->chFocusIndex + iSteps;

    while (iFocus < 0) {
        iFocus += SETTINGS_ITEM_COUNT;
    }
    while (iFocus >= SETTINGS_ITEM_COUNT) {
        iFocus -= SETTINGS_ITEM_COUNT;
    }

    ptThis->chFocusIndex = (uint8_t)iFocus;
    settings_page_make_focus_visible(ptThis);
}

static void settings_page_on_key(Left_List_Id_t *ptThis, Key_Id_t tKey)
{
    switch (tKey) {
    case KEY_UP:
        settings_page_move_focus(ptThis, -1);
        break;
    case KEY_DOWN:
        settings_page_move_focus(ptThis, 1);
        break;
    case KEY_ENTER:
    case KEY_ESC:
    default:
        break;
    }
}

void arm_2d_scene_settings_move_focus(int_fast8_t iSteps)
{
    settings_page_move_focus(&s_tSettingsPage, iSteps);
}

static void settings_page_update_scroll(Left_List_Id_t *ptThis,
                                        int16_t iRowHeight,
                                        bool bIsNewFrame)
{
    int16_t iTargetOffset = ptThis->chTopIndex * iRowHeight;

    if (iTargetOffset != ptThis->iScrollTargetOffset) {
        ptThis->iScrollStartOffset = ptThis->iScrollOffset;
        ptThis->iScrollTargetOffset = iTargetOffset;
        ptThis->lScrollTimestamp = 0;
        ptThis->bScrollActive = true;
    }

    if (bIsNewFrame && ptThis->bScrollActive) {
        int32_t nResult = ptThis->iScrollOffset;

        if (arm_2d_helper_time_half_cos_slider(
                ptThis->iScrollStartOffset,
                ptThis->iScrollTargetOffset,
                SETTINGS_SCROLL_MS,
                &nResult,
                &ptThis->lScrollTimestamp)) {

            nResult = ptThis->iScrollTargetOffset;
            ptThis->bScrollActive = false;
        }

        ptThis->iScrollOffset = (int16_t)nResult;
    }
}

static void settings_page_draw_left_list(Left_List_Id_t *ptThis,
                                         const arm_2d_tile_t *ptTile,
                                         const settings_layout_t *ptLayout,
                                         float fItemScale,
                                         bool bIsNewFrame)
{
    settings_page_update_scroll(ptThis, ptLayout->iRowHeight, bIsNewFrame);

    arm_2d_container(ptTile, __left_list, &ptLayout->tLeft) {

        __settings_fill_colour(&__left_list, NULL, SETTINGS_COLOUR_LEFT_BG);

        int16_t iFirstItem = ptThis->iScrollOffset / ptLayout->iRowHeight;
        int16_t iOffsetY = ptThis->iScrollOffset % ptLayout->iRowHeight;

        for (int_fast16_t i = 0; i < SETTINGS_VISIBLE_ROWS + 1; i++) {
            int16_t iItem = iFirstItem + i;
            arm_2d_region_t tRow;
            arm_2d_region_t tVisibleRow;
            arm_2d_region_t tTextRegion;
            uint32_t wRowColour;

            if (iItem < 0 || iItem >= SETTINGS_ITEM_COUNT) {
                continue;
            }

            tRow = (arm_2d_region_t) {
                .tLocation = {
                    .iX = 0,
                    .iY = i * ptLayout->iRowHeight - iOffsetY,
                },
                .tSize = {
                    .iWidth = __left_list_canvas.tSize.iWidth,
                    .iHeight = ptLayout->iRowHeight,
                },
            };

            if (!arm_2d_region_intersect(&tRow, &__left_list_canvas, &tVisibleRow)) {
                continue;
            }

            wRowColour = (iItem == ptThis->chFocusIndex)
                       ? SETTINGS_COLOUR_FOCUS
                       : SETTINGS_COLOUR_LEFT_BG;

            __settings_fill_colour(&__left_list, &tRow, wRowColour);

            tTextRegion = __settings_text_region(tRow, fItemScale);

            arm_lcd_text_set_target_framebuffer(&__left_list);
            arm_lcd_text_set_font(&ARM_2D_FONT_6x8.use_as__arm_2d_font_t);
            arm_lcd_text_set_scale(fItemScale);
            arm_lcd_text_set_draw_region(&tTextRegion);
            arm_lcd_text_set_colour(SETTINGS_COLOUR_TEXT, wRowColour);
            arm_lcd_text_location(0, 2);
            arm_lcd_printf("Item%d", (int)iItem);

            arm_lcd_text_set_draw_region(NULL);
            arm_lcd_text_set_scale(1.0f);

            tRow.tLocation.iY += ptLayout->iRowHeight - SETTINGS_DIVIDER_SIZE;
            tRow.tSize.iHeight = SETTINGS_DIVIDER_SIZE;
            __settings_fill_colour(&__left_list, &tRow, SETTINGS_COLOUR_LINE);
        }
    }
}

static void settings_page_show(Left_List_Id_t *ptThis,
                               const arm_2d_tile_t *ptTile,
                               const arm_2d_region_t *ptCanvas,
                               bool bIsNewFrame)
{
    ARM_2D_UNUSED(bIsNewFrame);

    settings_layout_t tLayout;
    float fTitleScale = ptCanvas->tSize.iWidth >= 480 ? 3.5f : 2.2f;
    float fItemScale = ptCanvas->tSize.iWidth >= 480 ? 3.0f : 2.0f;

    __settings_make_layout(ptCanvas, &tLayout);

    __settings_fill_colour(ptTile, ptCanvas, SETTINGS_COLOUR_SCREEN);

#if defined(RTE_Acceleration_Arm_2D_Alpha_Blending)
    draw_round_corner_box(ptTile, &tLayout.tPanel, SETTINGS_COLOUR_PANEL, 255);
    ARM_2D_OP_WAIT_ASYNC();
#else
    __settings_fill_colour(ptTile, &tLayout.tPanel, SETTINGS_COLOUR_PANEL);
#endif

    __settings_fill_colour(ptTile, &tLayout.tHeader, SETTINGS_COLOUR_HEADER);
    __settings_fill_colour(ptTile, &tLayout.tLeft, SETTINGS_COLOUR_LEFT_BG);
    __settings_fill_colour(ptTile, &tLayout.tRight, SETTINGS_COLOUR_RIGHT_BG);

    do {
        arm_2d_region_t tTextRegion = __settings_text_region(tLayout.tHeader,
                                                             fTitleScale);
        __settings_draw_text(ptTile,
                             &tTextRegion,
                             SETTINGS_COLOUR_TEXT,
                             SETTINGS_COLOUR_HEADER,
                             fTitleScale,
                             3,
                             "setting");
    } while (0);

    settings_page_draw_left_list(ptThis,
                                 ptTile,
                                 &tLayout,
                                 fItemScale,
                                 bIsNewFrame);

    do {
        arm_2d_region_t tLine = {
            .tLocation = {
                .iX = tLayout.tPanel.tLocation.iX,
                .iY = tLayout.tHeader.tLocation.iY + tLayout.tHeader.tSize.iHeight,
            },
            .tSize = {
                .iWidth = tLayout.tPanel.tSize.iWidth,
                .iHeight = SETTINGS_DIVIDER_SIZE,
            },
        };
        __settings_fill_colour(ptTile, &tLine, SETTINGS_COLOUR_LINE);
    } while (0);

    do {
        arm_2d_region_t tLine = {
            .tLocation = {
                .iX = tLayout.tLeft.tLocation.iX + tLayout.tLeft.tSize.iWidth,
                .iY = tLayout.tBody.tLocation.iY,
            },
            .tSize = {
                .iWidth = SETTINGS_DIVIDER_SIZE,
                .iHeight = tLayout.tBody.tSize.iHeight,
            },
        };
        __settings_fill_colour(ptTile, &tLine, SETTINGS_COLOUR_LINE);
    } while (0);
}

/*============================ IMPLEMENTATION ================================*/

static void __on_scene_settings_load(arm_2d_scene_t *ptScene)
{
    user_scene_settings_t *ptThis = (user_scene_settings_t *)ptScene;
    ARM_2D_UNUSED(ptThis);

#if __USER_SCENE_SETTINGS_USE_LMSK__ 
    ARM_LMSK_GROUP_ON_LOAD();
#endif

}

static void __after_scene_settings_switching(arm_2d_scene_t *ptScene)
{
    user_scene_settings_t *ptThis = (user_scene_settings_t *)ptScene;
    ARM_2D_UNUSED(ptThis);

}

static void __on_scene_settings_depose(arm_2d_scene_t *ptScene)
{
    user_scene_settings_t *ptThis = (user_scene_settings_t *)ptScene;
    ARM_2D_UNUSED(ptThis);

    /*--------------------- insert your depose code begin --------------------*/

#if __USER_SCENE_SETTINGS_USE_LMSK__ 
    ARM_LMSK_GROUP_DEPOSE();
#endif

    /*---------------------- insert your depose code end  --------------------*/

    arm_foreach(int64_t,this.lTimestamp, ptItem) {
        *ptItem = 0;
    }
    ptScene->ptPlayer = NULL;
    if (!this.bUserAllocated) {
        __arm_2d_free_scratch_memory(ARM_2D_MEM_TYPE_UNSPECIFIED, ptScene);
    }
}

/*----------------------------------------------------------------------------*
 * Scene settings                                                                    *
 *----------------------------------------------------------------------------*/
#if 0  /* deprecated */
static void __on_scene_settings_background_start(arm_2d_scene_t *ptScene)
{
    user_scene_settings_t *ptThis = (user_scene_settings_t *)ptScene;
    ARM_2D_UNUSED(ptThis);

}

static void __on_scene_settings_background_complete(arm_2d_scene_t *ptScene)
{
    user_scene_settings_t *ptThis = (user_scene_settings_t *)ptScene;
    ARM_2D_UNUSED(ptThis);

}
#endif


static void __on_scene_settings_frame_start(arm_2d_scene_t *ptScene)
{
    user_scene_settings_t *ptThis = (user_scene_settings_t *)ptScene;
    ARM_2D_UNUSED(ptThis);

#if __USER_SCENE_SETTINGS_USE_LMSK__ 
    ARM_LMSK_GROUP_ON_FRAME_START();
#endif

}

static void __on_scene_settings_frame_complete(arm_2d_scene_t *ptScene)
{
    user_scene_settings_t *ptThis = (user_scene_settings_t *)ptScene;
    ARM_2D_UNUSED(ptThis);

#if __USER_SCENE_SETTINGS_USE_LMSK__ 
    ARM_LMSK_GROUP_ON_FRAME_COMPLETE();
#endif

#if SETTINGS_DEMO_AUTO_FOCUS
    if (arm_2d_helper_is_time_out(300, &this.lTimestamp[0])) {
        static int_fast8_t s_chDirection = 1;
        static bool s_bIgnoreNextWrap = false;

        uint8_t chOldFocus = s_tSettingsPage.chFocusIndex;

        settings_page_move_focus(&s_tSettingsPage, s_chDirection);

        if (s_chDirection > 0) {
            if (chOldFocus == SETTINGS_ITEM_COUNT - 1
            &&  s_tSettingsPage.chFocusIndex == 0) {

                if (s_bIgnoreNextWrap) {
                    s_bIgnoreNextWrap = false;
                } else {
                    s_chDirection = -1;
                    s_bIgnoreNextWrap = true;
                }
            }
        } else {
            if (chOldFocus == 0
            &&  s_tSettingsPage.chFocusIndex == SETTINGS_ITEM_COUNT - 1) {

                if (s_bIgnoreNextWrap) {
                    s_bIgnoreNextWrap = false;
                } else {
                    s_chDirection = 1;
                    s_bIgnoreNextWrap = true;
                }
            }
        }
    }
#endif
}

static void __before_scene_settings_switching_out(arm_2d_scene_t *ptScene)
{
    user_scene_settings_t *ptThis = (user_scene_settings_t *)ptScene;
    ARM_2D_UNUSED(ptThis);

}

static
IMPL_PFB_ON_DRAW(__pfb_draw_scene_settings_handler)
{
    ARM_2D_PARAM(pTarget);
    ARM_2D_PARAM(ptTile);
    ARM_2D_PARAM(bIsNewFrame);

    user_scene_settings_t *ptThis = (user_scene_settings_t *)pTarget;

    arm_2d_canvas(ptTile, __top_canvas) {
    /*-----------------------draw the scene begin-----------------------*/
        settings_page_show(&s_tSettingsPage,
                           ptTile,
                           &__top_canvas,
                           bIsNewFrame);
    /*-----------------------draw the scene end  -----------------------*/
    }
    ARM_2D_OP_WAIT_ASYNC();

    return arm_fsm_rt_cpl;
}

ARM_NONNULL(1)
user_scene_settings_t *__arm_2d_scene_settings_init(   arm_2d_scene_player_t *ptDispAdapter, 
                                        user_scene_settings_t *ptThis)
{
    bool bUserAllocated = false;
    assert(NULL != ptDispAdapter);

    s_tDirtyRegions[dimof(s_tDirtyRegions)-1].ptNext = NULL;

    /* get the screen region */
    // arm_2d_region_t __top_canvas
    //     = arm_2d_helper_pfb_get_display_area(
    //         &ptDispAdapter->use_as__arm_2d_helper_pfb_t);
    
    /* initialise dirty region 0 at runtime
     * this demo shows that we create a region in the centre of a screen(320*240)
     * for a image stored in the tile c_tileCMSISLogoMask
     */
    // arm_2d_align_centre(__top_canvas, c_tileCMSISLogoMask.tRegion.tSize) {
    //     s_tDirtyRegions[0].tRegion = __centre_region;
    // }

    // s_tDirtyRegions[dimof(s_tDirtyRegions)-1].tRegion.tSize.iWidth 
    //                                                     = __top_canvas.tSize.iWidth;

    if (NULL == ptThis) {
        ptThis = (user_scene_settings_t *)
                    __arm_2d_allocate_scratch_memory(   sizeof(user_scene_settings_t),
                                                        __alignof__(user_scene_settings_t),
                                                        ARM_2D_MEM_TYPE_UNSPECIFIED);
        assert(NULL != ptThis);
        if (NULL == ptThis) {
            return NULL;
        }
    } else {
        bUserAllocated = true;
    }

    memset(ptThis, 0, sizeof(user_scene_settings_t));

    settings_page_init(&s_tSettingsPage);

    *ptThis = (user_scene_settings_t){
        .use_as__arm_2d_scene_t = {

            /* the canvas colour */
            .tCanvas = {GLCD_COLOR_BLACK}, 

            /* Please uncommon the callbacks if you need them
             */
            .fnOnLoad       = &__on_scene_settings_load,
            .fnScene        = &__pfb_draw_scene_settings_handler,
            .fnAfterSwitch  = &__after_scene_settings_switching,

            /* if you want to use predefined dirty region list, please uncomment the following code */
            //.ptDirtyRegion  = (arm_2d_region_list_item_t *)s_tDirtyRegions,
            
            //.fnOnBGStart    = &__on_scene_settings_background_start,        /* deprecated */
            //.fnOnBGComplete = &__on_scene_settings_background_complete,     /* deprecated */
            .fnOnFrameStart = &__on_scene_settings_frame_start,
            .fnBeforeSwitchOut = &__before_scene_settings_switching_out,
            .fnOnFrameCPL   = &__on_scene_settings_frame_complete,
            .fnDepose       = &__on_scene_settings_depose,

            .bUseDirtyRegionHelper = false,
        },
        .bUserAllocated = bUserAllocated,
    };

    /* ------------   initialize members of user_scene_settings_t begin ---------------*/

#if __USER_SCENE_SETTINGS_USE_LMSK__ 
    ARM_LMSK_ITEM_INIT_WITH_ROM(SETTINGS_LMSK_CMSIS, c_lmskCMSISLogo, 1881);
#endif
    /* ------------   initialize members of user_scene_settings_t end   ---------------*/

    arm_2d_scene_player_append_scenes(  ptDispAdapter, 
                                        &this.use_as__arm_2d_scene_t, 
                                        1);

    return ptThis;
}


#if defined(__clang__)
#   pragma clang diagnostic pop
#endif

#endif


    