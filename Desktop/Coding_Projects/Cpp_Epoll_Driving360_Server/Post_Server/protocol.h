#pragma once

typedef struct head // 请求头
{
	int type; // 请求体业务类型
	// 1-登录 2-注册 3-图片（特征数据）上传 （3-图片重传，原本是8，现在也是3) 
	// 4-视频列表查询 5-视频上传（非视频本体） 6-视频播放请求 7-视频播放记录上传 
	// 9-验证码 10-图片列表查询
	int length; // 请求体字节长度
	char CRC[10]; // 用于CRC校验
}HEAD;

typedef struct login // 1-登录
{
	char account[20];
	char pwd[40];
}LOGIN;

typedef struct vCode // 9-点击验证码按钮
{
	char account[20];
}VCODE;

typedef struct regist // 2-注册 
{
	char account[20];
	char nickname[30];
	char vCode[10]; // 验证码
	char pwd[40];
}REGIST;

typedef struct resUser // 登录注册反馈体
{
	int type; // 1-登录失败 2-注册失败 3-成功 4-网络错误
	char msg[30];
}RESUSER;

typedef struct videoUpload // 5-视频上传请求体
{
	char account[20]; // 上传视频用户账号
	char name[30]; // 视频名称
	char path[50]; // 视频路径
	char imagePath[50]; // 封面路径
	int frame; // 总帧数
	char date[30]; // 上传时间
	char location[100]; // 地点
	int mode; //视频模式（1=行车，2=倒车，3=鸟瞰）
}VIDEOUPLOAD;

typedef struct playbackRecord // 7-播放记录上传请求体
{
	char name[30]; // 视频名称
	int frame; // 已播帧数
	char account[20]; // 观看用户
}PLAYBACKRECORD;

typedef struct feedbackVideo // 视频上传/播放记录上传反馈体
{
	int type; // 1-成功 2-失败
	char msg[30];
}FEEDVIDEO;

typedef struct imagePath // 视频列表查询请求体
{
	int page; // 页码
	char account[20]; // 观看用户
}VIDEOLIST;

typedef struct video // 6-视频播放请求
{
	char name[30]; // 视频名
	int totalFrame; // 总帧数
	int playFrame; // 已播帧数 
	char path[50]; // 视频路径
	char imagePath[50]; // 封面路径
}VIDEO;

typedef struct feedbackList // 视频列表返回大结构体 → 当前页码；总页码；视频结构体数组[6]
{
	int page; // 当前页码
	int totalPage; // 总页码
	char account[20]; // 观看用户
	VIDEO video[6];
	int count; // 实际视频数量 可能不足6条
}FEEDLIST;
// 视频列表返回大结构体 → 当前页码；总页码；视频结构体数组[6]

typedef struct imageUpload // 3-图片上传请求体
{
	char name[30]; // 图片名称
	char account[20]; // 上传者
	char data[1000]; // 一次上传的分片大小
	int currentLen; // 当前分片字节
	int index; // 当前分片索引（第几个）从0开始

	int totalNum; // 原文件总分片数量 
	int totalLen; // 原文件字节数
}IMAGEUPLOAD;

typedef struct imageReupload // 3-图片重传
{
	char name[30]; // 图片名称
	int index[200]; // 需要重传的分片索引
}IMAGEREUPLOAD;

typedef struct fileend // 3-文件发送完成确认请求体
{
	char username[20];
	char filename[100];
	int flag;
	char path[50]; // 图片本地路径
}FILEEND;

typedef struct filesuccess // 服务器返回体，服务器->客户端，告知客户端成功拼合文件
{
	char filename[100]; //文件名
	int flag;
}FILESUCCESS;

typedef struct mergeSave // 服务器内部调用、当图片传完保存图片
{
	long mtype;	// 给消息队列用，必须放在第一个字段
	char name[30]; // 图片名称
	char account[20]; // 上传者
	char date[30]; // 上传时间
	char server_path[50]; // 图片在服务器的保存路径
	char client_path[50]; // 图片在客户端的保存路径
}MERGESAVE;

typedef struct imageList  // 10-图片列表查询请求体
{
	int page; // 页码
	char account[20]; // 观看用户
}IMAGELIST;

typedef struct image // 单张特征图片信息体
{
	char name[30]; // 图片名称
	char path[50]; // 图片本地路径
}IMAGE;

typedef struct feedImageList // 特征图片列表返回体，内含多张特征图片
{
	int page; // 当前页码
	int totalPage; // 总页码
	char account[20]; // 观看用户
	IMAGE image[6];
	int count; // 实际图片数量 可能不足6条
}FEEDIMAGELIST;

// 新增心跳包结构体  type=100
typedef struct heartbeat
{
	char account[20]; // 当前在线的用户名
}HEARTBEAT;
