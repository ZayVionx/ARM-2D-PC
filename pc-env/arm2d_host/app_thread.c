#include "Virtual_TFT_Port.h"
#include "arm_2d_disp_adapter_0.h"
// #include "gui.h"
#include "arm_2d_scene_settings.h"

int app_2d_main_thread(void *argument)
{
    // gui_init();

    // disp_adapter0_nano_prepare(NULL);

    // while (!VT_is_request_quit()) {
    //     // gui_task();

    //     DISP_ADAPTER0_NANO_DRAW() {
    //         // gui_draw(ptTile, bIsNewFrame);
    //         ARM_2D_OP_WAIT_ASYNC();
    //     }
    // }

    arm_2d_scene_settings_init(&DISP0_ADAPTER);

    while (!VT_is_request_quit()) {
        __disp_adapter0_task();
    }

    return 0;
}
