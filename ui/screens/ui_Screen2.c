//===========================================================
// LVGL 图片浏览器 Screen2
// 支持搜索目录 PNG 文件、点击查看、左右切换
//===========================================================

#include "../ui.h"
#include <stdio.h>
#include <dirent.h>
#include <string.h>

#define MAX_PIC 100

//===========================================================
// 全局变量与对象
//===========================================================

// 图片信息缓存
static char pic_path[MAX_PIC][256];    // 完整路径，例如 A:/root/sigma.png
static char pic_name[MAX_PIC][128];    // 文件名，例如 sigma.png
static int  pic_index = -1;
static int  current_index = 0;

// 界面对象
lv_obj_t *ui_Screen2 = NULL;
lv_obj_t *ui_searchboximg = NULL;
lv_obj_t *ui_Keyboardimg = NULL;
lv_obj_t *ui_imglist = NULL;
lv_obj_t *ui_searchimg = NULL;
lv_obj_t *ui_searchlb = NULL;
lv_obj_t *ui_back1 = NULL;
lv_obj_t *ui_scr2back = NULL;

// 图片查看器对象
static lv_obj_t *viewer_cont = NULL;
static lv_obj_t *img_obj = NULL;

//===========================================================
// 工具函数：图片切换显示
//===========================================================
static void show_image(int index)
{
    if (index < 0) index = pic_index;
    if (index > pic_index) index = 0;

    const void *old_src = NULL;
    if (img_obj) {
        old_src = lv_img_get_src(img_obj);
    }

    current_index = index;
    lv_img_set_src(img_obj, pic_path[current_index]);
    lv_obj_center(img_obj);

    if (old_src != NULL) {
        lv_img_cache_invalidate_src(old_src);
    }
}

//===========================================================
// 图片查看器按钮事件
//===========================================================
static void btn_prev_event(lv_event_t *e) { show_image(current_index - 1); }
static void btn_next_event(lv_event_t *e) { show_image(current_index + 1); }

static void btn_exit_event(lv_event_t *e)
{
    lv_obj_del(viewer_cont);
    const void *old_src = lv_img_get_src(img_obj);
    lv_img_cache_invalidate_src(old_src);
    viewer_cont = NULL;
    img_obj = NULL;
}

//===========================================================
// 打开图片查看器
//===========================================================
static void open_image_viewer(int index)
{
    viewer_cont = lv_obj_create(lv_scr_act());
    lv_obj_remove_style_all(viewer_cont);
    lv_obj_set_size(viewer_cont, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(viewer_cont, lv_color_hex(0x000000), 0);
    lv_obj_set_style_bg_opa(viewer_cont, 100, 0);
    lv_obj_move_foreground(viewer_cont);
    lv_obj_add_flag(viewer_cont, LV_OBJ_FLAG_CLICKABLE);

    img_obj = lv_img_create(viewer_cont);
    lv_obj_center(img_obj);
    show_image(index);

    // 左按钮
    lv_obj_t *btn_prev = lv_btn_create(viewer_cont);
    lv_obj_set_size(btn_prev, 60, 60);
    lv_obj_align(btn_prev, LV_ALIGN_LEFT_MID, 20, 0);
    lv_obj_add_event_cb(btn_prev, btn_prev_event, LV_EVENT_CLICKED, NULL);
    lv_obj_t *label_prev = lv_label_create(btn_prev);
    lv_label_set_text(label_prev, "<");
    lv_obj_center(label_prev);

    // 右按钮
    lv_obj_t *btn_next = lv_btn_create(viewer_cont);
    lv_obj_set_size(btn_next, 60, 60);
    lv_obj_align(btn_next, LV_ALIGN_RIGHT_MID, -20, 0);
    lv_obj_add_event_cb(btn_next, btn_next_event, LV_EVENT_CLICKED, NULL);
    lv_obj_t *label_next = lv_label_create(btn_next);
    lv_label_set_text(label_next, ">");
    lv_obj_center(label_next);

    // 退出按钮
    lv_obj_t *btn_exit = lv_btn_create(viewer_cont);
    lv_obj_set_size(btn_exit, 80, 40);
    lv_obj_align(btn_exit, LV_ALIGN_TOP_RIGHT, -10, 10);
    lv_obj_add_event_cb(btn_exit, btn_exit_event, LV_EVENT_CLICKED, NULL);
    lv_obj_t *label_exit = lv_label_create(btn_exit);
    lv_label_set_text(label_exit, "Exit");
    lv_obj_center(label_exit);
}

//===========================================================
// 图片列表按钮事件：点击打开查看器
//===========================================================
static void btn_event_handler(lv_event_t *e)
{
    int index = (int)(intptr_t)lv_event_get_user_data(e);
    printf("[UI] 打开图片: %s\n", pic_path[index]);

    if (img_obj == NULL)
        open_image_viewer(index);
    else
        show_image(index);
}

//===========================================================
// 虚拟键盘事件回调
//===========================================================
void ui_event_cb_Keyboardimg(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *ta = lv_event_get_target(e);
    lv_obj_t *kb = lv_event_get_user_data(e);

    if (code == LV_EVENT_FOCUSED) {
        lv_keyboard_set_textarea(kb, ta);
        lv_obj_clear_flag(kb, LV_OBJ_FLAG_HIDDEN);
    } else if (code == LV_EVENT_DEFOCUSED) {
        lv_keyboard_set_textarea(kb, NULL);
        lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);
    }
}

//===========================================================
// 返回按钮事件
//===========================================================
void ui_event_back1(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        _ui_screen_change(&ui_Screen1, LV_SCR_LOAD_ANIM_FADE_ON, 50, 0, &ui_Screen1_screen_init);
    }
}

//===========================================================
// 搜索目录中的 PNG 文件
//===========================================================
void search_pic(const char *adr)
{
    DIR *dirfp = opendir(adr);
    if (dirfp == NULL) {
        perror("opendir error");
        return;
    }

    pic_index = -1;
    struct dirent *info;

    while ((info = readdir(dirfp)) != NULL) {
        if (info->d_type == DT_REG) {
            const char *ext = strrchr(info->d_name, '.');
            if (ext && strcmp(ext, ".png") == 0) {
                pic_index++;
                if (pic_index >= MAX_PIC) break;

                if (adr[strlen(adr) - 1] == '/')
                    snprintf(pic_path[pic_index], sizeof(pic_path[pic_index]), "A:%s%s", adr, info->d_name);
                else
                    snprintf(pic_path[pic_index], sizeof(pic_path[pic_index]), "A:%s/%s", adr, info->d_name);

                snprintf(pic_name[pic_index], sizeof(pic_name[pic_index]), "%s", info->d_name);
            }
        }
    }
    closedir(dirfp);
}

//===========================================================
// 更新图片列表
//===========================================================
void update_imglist(void)
{
    lv_obj_clean(ui_imglist);

    if (pic_index < 0) {
        lv_list_add_text(ui_imglist, "PNG files not found!");
        return;
    }

    for (int i = 0; i <= pic_index; i++) {
        lv_obj_t *btn = lv_list_add_btn(ui_imglist, LV_SYMBOL_IMAGE, pic_name[i]);
        lv_obj_add_event_cb(btn, btn_event_handler, LV_EVENT_CLICKED, (void *)(intptr_t)i);
    }
}

//===========================================================
// 搜索按钮事件
//===========================================================
void searchimg_event(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        const char *path = lv_textarea_get_text(ui_searchboximg);
        printf("[UI] 扫描路径: %s\n", path);
        search_pic(path);
        update_imglist();
    }
}

//===========================================================
// 界面初始化
//===========================================================
void ui_Screen2_screen_init(void)
{
    ui_Screen2 = lv_obj_create(NULL);
    lv_obj_clear_flag(ui_Screen2, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(ui_Screen2, lv_color_hex(0x435ED9), 0);
    lv_obj_set_style_bg_grad_color(ui_Screen2, lv_color_hex(0xFB5C9D), 0);
    lv_obj_set_style_bg_grad_dir(ui_Screen2, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_bg_grad_stop(ui_Screen2, 100, 0);

    ui_searchboximg = lv_textarea_create(ui_Screen2);
    lv_obj_set_size(ui_searchboximg, 400, 50);
    lv_obj_align(ui_searchboximg, LV_ALIGN_TOP_MID, -200, 10);
    lv_textarea_set_placeholder_text(ui_searchboximg, "Enter the path like 'A:/root'");

    ui_searchimg = lv_btn_create(ui_Screen2);
    lv_obj_set_size(ui_searchimg, 100, 50);
    lv_obj_align(ui_searchimg, LV_ALIGN_TOP_MID, -450, 10);
    lv_obj_clear_flag(ui_searchimg, LV_OBJ_FLAG_SCROLLABLE);

    ui_searchlb = lv_label_create(ui_searchimg);
    lv_label_set_text(ui_searchlb, "search");
    lv_obj_center(ui_searchlb);
    lv_obj_add_event_cb(ui_searchimg, searchimg_event, LV_EVENT_CLICKED, NULL);

    ui_imglist = lv_list_create(ui_Screen2);
    lv_obj_set_size(ui_imglist, 1024, 400);
    lv_obj_align(ui_imglist, LV_ALIGN_TOP_MID, 0, 80);

    ui_back1 = lv_btn_create(ui_Screen2);
    lv_obj_set_size(ui_back1, 100, 50);
    lv_obj_align(ui_back1, LV_ALIGN_CENTER, 450, -265);
    lv_obj_clear_flag(ui_back1, LV_OBJ_FLAG_SCROLLABLE);

    ui_scr2back = lv_label_create(ui_back1);
    lv_label_set_text(ui_scr2back, "back");
    lv_obj_center(ui_scr2back);
    lv_obj_add_event_cb(ui_back1, ui_event_back1, LV_EVENT_ALL, NULL);

    ui_Keyboardimg = lv_keyboard_create(ui_Screen2);
    lv_obj_set_size(ui_Keyboardimg, 1024, 250);
    lv_obj_align(ui_Keyboardimg, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_add_flag(ui_Keyboardimg, LV_OBJ_FLAG_HIDDEN);
    lv_keyboard_set_textarea(ui_Keyboardimg, ui_searchboximg);
    lv_obj_add_event_cb(ui_searchboximg, ui_event_cb_Keyboardimg, LV_EVENT_ALL, ui_Keyboardimg);
}

//===========================================================
// 界面销毁
//===========================================================
void ui_Screen2_screen_destroy(void)
{
    if (ui_Screen2)
        lv_obj_del(ui_Screen2);
    ui_Screen2 = ui_searchboximg = ui_Keyboardimg = ui_imglist =
        ui_searchimg = ui_back1 = NULL;
}
