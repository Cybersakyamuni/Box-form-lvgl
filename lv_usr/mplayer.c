
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include "mplayer.h"
 #include <fcntl.h>

#define FIFO_PATH "/root/fifo"//"/tmp/mplayer_fifo"

static struct mplayer_info *mplayer = NULL;
void send_to_fifo_nonblock(const char *cmd)
{
	int fd = open(FIFO_PATH, O_WRONLY | O_NONBLOCK);
	if (fd == -1)
	{
		perror("打开 FIFO 失败");
		return;
	}

	write(fd, cmd, strlen(cmd));
	write(fd, "\n", 1); // 添加换行符
	close(fd);
}
// 获取视频播放时长，单位为秒
static double mplayer_get_av_time(char *av_path)
{
	FILE *fp;
	char buffer[1024] = {0};

	snprintf(buffer, sizeof(buffer), "mplayer -identify -frames 0 -vo null -ao null %s 2>/dev/null | grep ID_LENGTH", av_path);
	// 使用popen执行命令并获取输出
	fp = popen(buffer, "r");
	if (fp == NULL)
	{
		perror("popen failed");
		return -1.0;
	}

	memset(buffer, 0, sizeof(buffer));
	// 读取命令输出
	while (fgets(buffer, sizeof(buffer), fp) != NULL)
	{
		// 去除换行符
		buffer[strcspn(buffer, "\n")] = 0;

		if (strstr(buffer, "ID_LENGTH=")) // 判断是否获取总时长的返回
		{
			pclose(fp);
			return atof(buffer + strlen("ID_LENGTH="));
		}
	}
	// 关闭管道
	pclose(fp);
	return -1.0;
}

int mplayer_stop(void)
{
	if (mplayer == NULL)
	{
		return 0;
	}

	if (mplayer->playing)
	{
		send_to_fifo_nonblock("quit");
		while (mplayer->playing != 0)
			;
		// mplayer->playing = 0;
	}

	// 关闭管道
	int status = pclose(mplayer->fp);
	if (status == -1)
	{
		perror("pclose failed");
	}
	free(mplayer);
	mplayer = NULL;
	return 0;
}

static void *mplayer_thread(void *arg)
{
	struct mplayer_info *mplayer = (struct mplayer_info *)arg;
	char buffer[128] = {0};
	while (mplayer->playing)
	{
		memset(buffer, 0, sizeof(buffer));
		// 读取命令输出
		if (fgets(buffer, sizeof(buffer), mplayer->fp) == NULL)
			continue;
		// 去除换行符
		buffer[strcspn(buffer, "\n")] = 0;
		if (strstr(buffer, "ANS_TIME_POSITION=")) // 判断是否获取播放时间的返回
		{
			mplayer->pos = atof(buffer + strlen("ANS_TIME_POSITION="));
		}
		if (strstr(buffer, "Exiting...")) // 判断是否播放结束
		{
			printf("mplayer exit...\n");
			mplayer->playing = 0;
			break;
		}
		usleep(1000);
	}
	return NULL;
}

int mplayer_start(char *av_path, int screen_w, int screen_h, int x, int y)
{
	mplayer_stop();
	mplayer = calloc(1, sizeof(struct mplayer_info));
	if (!mplayer)
	{
		perror("calloc failed");
		return -1;
	}

	mplayer->total_time = mplayer_get_av_time(av_path);
	mplayer->width = screen_w;
	mplayer->height = screen_h;
	mplayer->x = x;
	mplayer->y = y;
	mplayer->playing = 1;
	mplayer->volume = 20;
	mplayer->speed = 1.0;
	mplayer->pos = 0.0;
	mplayer->mute = 0;

	// 如果控制管道不存在就创建
	if (access(FIFO_PATH, F_OK) == -1)
	{
		if (mkfifo(FIFO_PATH, 0666) == -1)
		{
			perror("mkfifo failed");
			goto fail;
		}
	}

	// ------------------------------------------------------
	// 1. 获取视频原始宽高（通过 mplayer -identify）
	// ------------------------------------------------------
	FILE *fp_info;
	char cmd_info[512], line[256];
	int video_w = 0, video_h = 0;

	snprintf(cmd_info, sizeof(cmd_info),
			 "mplayer -identify -frames 0 -vo null -ao null \"%s\" 2>/dev/null",
			 av_path);
	fp_info = popen(cmd_info, "r");
	if (fp_info)
	{
		while (fgets(line, sizeof(line), fp_info))
		{
			if (sscanf(line, "ID_VIDEO_WIDTH=%d", &video_w) == 1)
				continue;
			if (sscanf(line, "ID_VIDEO_HEIGHT=%d", &video_h) == 1)
				continue;
		}
		pclose(fp_info);
	}

	// 如果没读到分辨率，就假设是 1280x720
	if (video_w == 0 || video_h == 0)
	{
		video_w = 1280;
		video_h = 720;
	}

	// ------------------------------------------------------
	// 2. 计算等比缩放后的尺寸
	// ------------------------------------------------------
	float screen_ratio = (float)screen_w / screen_h;
	float video_ratio = (float)video_w / video_h;
	int target_w, target_h, offset_x, offset_y;

	if (video_ratio > screen_ratio)
	{
		// 视频更宽，以屏幕宽度为基准
		target_w = screen_w;
		target_h = (int)(screen_w / video_ratio);
		offset_x = x;
		offset_y = y + (screen_h - target_h) / 2;
	}
	else
	{
		// 视频更窄，以屏幕高度为基准
		target_h = screen_h;
		target_w = (int)(screen_h * video_ratio);
		offset_x = x + (screen_w - target_w) / 2;
		offset_y = y;
	}

	// ------------------------------------------------------
	// 3. 拼接最终 mplayer 命令
	// ------------------------------------------------------
	char buffer[1024];
	snprintf(buffer, sizeof(buffer),
			 "mplayer -vo fbdev2:/dev/fb0 "
			 "-vf scale=%d:%d,dsize=%d:%d "
			 "-geometry +%d+%d "
			 "-input file=" FIFO_PATH " "
			 "-sws 1 "
			 "-lavdopts threads=8:fast:skiploopfilter=all:lowres=2 "
			 "-framedrop "
			 "-autosync 30 "
			 "-nocache "
			 "-quiet "
			 "\"%s\" &",
			 target_w, target_h, target_w, target_h,
			 offset_x, offset_y, av_path);

	// ------------------------------------------------------
	// 4. 启动 mplayer 播放
	// ------------------------------------------------------
	mplayer->fp = popen(buffer, "r");
	if (!mplayer->fp)
	{
		perror("popen failed");
		goto fail;
	}

	if (pthread_create(&mplayer->tid, NULL, mplayer_thread, mplayer) != 0)
	{
		perror("pthread_create failed");
		goto fail;
	}
	if (pthread_detach(mplayer->tid) != 0)
	{
		perror("pthread_detach failed");
		goto fail;
	}

	return 0;

fail:
	free(mplayer);
	mplayer = NULL;
	return -1;
}

int mplayer_send_cmd(int prop, float value)
{
	char cmd[128] = {0};
	if (mplayer == NULL)
	{
		return -1;
	}

	switch (prop)
	{
	case MPLAYER_PAUSE: // 暂停播放
		if (mplayer->playing == 1)
		{
			send_to_fifo_nonblock("pause");
			mplayer->playing = 2;
		}
		break;
	case MPLAYER_RESUME: // 恢复播放
		if (mplayer->playing == 2)
		{
			send_to_fifo_nonblock("pause");
			mplayer->playing = 1;
		}

		break;
	case MPLAYER_MUTE_1: // 静音
		send_to_fifo_nonblock("mute 1");
		mplayer->mute = 1;
		break;
	case MPLAYER_MUTE_0: // 取消静音
		send_to_fifo_nonblock("mute 0");
		mplayer->mute = 0;
		break;
	case MPLAYER_FORWARD: // 快进
		send_to_fifo_nonblock("seek  +10");
		break;
	case MPLAYER_BACKWARD: // 快退
		send_to_fifo_nonblock("seek  -10");
		break;
	case MPLAYER_SET_VOLUME: // 设置音量
		snprintf(cmd, sizeof(cmd), "volume %d 1", (int)value);
		send_to_fifo_nonblock(cmd);
		mplayer->volume = (int)value;
		break;
	case MPLAYER_SET_SPEED: // 设置播放速度
		snprintf(cmd, sizeof(cmd), "speed_set %.1f ", value);
		send_to_fifo_nonblock(cmd);
		mplayer->speed = value;
		break;
	case MPLAYER_SET_SEEK: // 设置播放位置
		if (mplayer->playing == 1)
		{
			snprintf(cmd, sizeof(cmd), "seek   %d   1", (int)value);
			send_to_fifo_nonblock(cmd);
			mplayer->pos = value * mplayer->total_time / 100;
		}

		break;
	case MPLAYER_GET_SEEK: // 获取播放位置
		send_to_fifo_nonblock("get_time_pos");
		break;
	default:
		break;
	}
}

struct mplayer_info *mplayer_get_info(void)
{
	return mplayer;
}
