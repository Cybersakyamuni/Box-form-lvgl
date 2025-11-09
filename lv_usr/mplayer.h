#ifndef __MPLAYER_H
#define __MPLAYER_H

#include "lvgl/lvgl.h"
#include <stdio.h>
#include <pthread.h>

enum
{
	MPLAYER_PAUSE = 0,		// 暂停
	MPLAYER_RESUME,		// 继续
	MPLAYER_MUTE_1,		// 静音
	MPLAYER_MUTE_0,		// 取消静音
	MPLAYER_FORWARD,	// 快进
	MPLAYER_BACKWARD,	// 快退
	MPLAYER_SET_VOLUME, // 设置音量
	MPLAYER_SET_SPEED,	// 播放速度
	MPLAYER_SET_SEEK,	// 指定播放位置
	MPLAYER_GET_SEEK,	// 获取播放位置
};
struct mplayer_info
{
	int playing;	  // 0:空闲（线程mplayer_thread已回收）, 1:运行, 2：暂停
	int volume;		  // 音量
	int mute;		  // 是否静音,1:静音 0:非静音
	float speed;	  // 播放速度
	float pos;		  // 当前播放时长（单位：秒）
	float total_time; // 播放总时长（单位：秒）
	int width;		  // 视频宽度
	int height;		  // 视频高度
	int x;			  // 视频在屏幕上的x坐标
	int y;			  // 视频在屏幕上的y坐标
	FILE *fp;		  // mplayer进程的文件指针
	pthread_t tid;	  // mplayer进程的线程ID
};
int mplayer_start(char *av_path, int w, int h, int x, int y);
int mplayer_stop(void);
int mplayer_send_cmd(int prop, float value);
struct mplayer_info *mplayer_get_info(void);
#endif /* __MPLAYER_H */