SET(SOURCES screens/ui_Screen1.c
    screens/ui_Screen2.c
    screens/ui_Screen3.c
    screens/ui_Screen4.c
    screens/ui_Screen5.c
    ui.c
    components/ui_comp_hook.c
    ui_helpers.c
    ui_events.c
    images/ui_img_up_png.c
    images/ui_img_down_png.c
    images/ui_img_left_png.c
    images/ui_img_right_png.c
    images/ui_img_ding_png.c
    images/ui_img_dingdangcat_png.c
    images/ui_img_inhuman_png.c
    images/ui_img_rain_png.c
    images/ui_img_school_logo_png.c
    images/ui_img_sigma_png.c
    images/ui_img_logo1_png.c
    images/ui_img_logo2_png.c
    images/ui_img_logo3_png.c
    )
add_library(ui ${SOURCES})
target_link_libraries(ui PRIVATE lvgl_usr)


