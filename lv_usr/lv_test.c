#include "lv_test.h"
#include "lvgl/lvgl.h"
#include <pthread.h>
char *png_path[] =
    {
        "A:/root/sigma.png",
        "A:/root/dingdangcat.png",
        "A:/root/inhuman.png",
};

void img_decoder_timer_cb(struct _lv_timer_t *timer)
{
    uint8_t next_index = *(uint8_t *)(timer->user_data);
    lv_img_decoder_dsc_t dsc;
    lv_img_decoder_open(&dsc, png_path[next_index], lv_color_white(), 0);
    lv_img_decoder_close(&dsc); // 关闭图像解码器并释放解码器相关资源的函数

    lv_timer_del(timer); // 删除定时器
}

void event_cb(lv_event_t *e)
{
    lv_obj_t *img = lv_event_get_user_data(e);
    lv_obj_t *btn = lv_event_get_target(e);
    static uint8_t current_index = 0;

    // 1.从缓存显示当前图片
    lv_img_set_src(img, png_path[current_index]);
    lv_obj_move_foreground(btn); // 将按钮移到最上层

    // 2. 移除上张缓存,给显示下一张缓存留出空间
    signed char prev_index = current_index - 1;
    prev_index = prev_index < 0 ? (sizeof(png_path) / sizeof(png_path[0]) - 1) : prev_index;
    lv_img_cache_invalidate_src(png_path[prev_index]);

    static uint8_t next_index = 0;
    next_index = (current_index + 1) % (sizeof(png_path) / sizeof(png_path[0]));

    // 3. 开启线程缓存下一张
    lv_timer_t *timer = lv_timer_create(img_decoder_timer_cb, 500, &next_index); // 500ms后执行
    lv_timer_set_repeat_count(timer, 1); // 让定时器只执行一次

    // 更新索引
    current_index = next_index;
}

void lv_usr_test(void)
{
    lv_obj_t *scr = lv_scr_act();
    lv_obj_t *btn = lv_btn_create(scr);
    lv_obj_align(btn, LV_ALIGN_LEFT_MID, 0, 0);
    lv_obj_move_foreground(btn); // 将按钮移到最上层

    lv_obj_t *img = lv_img_create(lv_scr_act());
    lv_obj_center(img);

    lv_obj_add_event_cb(btn, event_cb, LV_EVENT_PRESSED, img);
}