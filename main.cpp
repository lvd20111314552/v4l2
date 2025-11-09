#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<fcntl.h>
#include<unistd.h>
#include<errno.h>
#include<sys/ioctl.h>
#include<iostream>

#include<linux/videodev2.h>
#include"sys/mman.h"

using namespace std;

//申请缓冲区数量
#define BUFFER_NUM 4

struct buf_app{
    void* start;
    int lenth;
};

int main(){
    //打开设备
    int fd = open("/dev/video0",O_RDWR);
    if(fd == -1){
        perror("open video error");
        return -1;
    }

    //设置视频捕获的格式
    int ret;
    v4l2_format fmt;
    fmt.type                = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    fmt.fmt.pix.height      = 720;
    fmt.fmt.pix.width       = 1280;
    fmt.fmt.pix.field       = V4L2_FIELD_NONE;
    fmt.fmt.pix.pixelformat = V4L2_PIX_FMT_MJPEG;
    ret= ioctl(fd,VIDIOC_S_FMT,&fmt);
    if(ret < 0){
        perror("set v4l2_format error: ");
        close(fd);
        return -1;
    }
    // memset(&fmt,0,sizeof(fmt));
    // fmt.type                = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    // ioctl(fd,VIDIOC_G_FMT,&fmt);
    // if(fmt.fmt.pix.height  == 720 && fmt.fmt.pix.width  == 1280 && fmt.fmt.pix.field  == V4L2_FIELD_NONE 
    //     && fmt.fmt.pix.pixelformat == V4L2_PIX_FMT_MJPEG){
    //         cout<<"fmt set success!"<<endl;
    //     }
    
    //向驱动申请缓冲区
    v4l2_requestbuffers req;
    memset(&req,0,sizeof(req));
    req.count           = BUFFER_NUM;
    req.type            = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    req.memory          = V4L2_MEMORY_MMAP;
    ret = ioctl(fd,VIDIOC_REQBUFS,&req);
    if(ret < 0){
        perror("requestbuffers set error: ");
        close(fd);
        return -1;
    }

    //内存映射
    buf_app* buf_a;
    buf_a = static_cast<buf_app*>(calloc(BUFFER_NUM,sizeof(buf_a)));
    if(buf_a == NULL){
        perror("calloc buf_a error: ");
        close(fd);
        return -1;
    }

    v4l2_buffer buf_v;
    for(int i = 0 ; i < BUFFER_NUM; i++){
        memset(&buf_v,0,sizeof(buf_v));
        buf_v.index     = i;
        buf_v.memory    = V4L2_MEMORY_MMAP;
        buf_v.type      = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        ret = ioctl(fd,VIDIOC_QUERYBUF,&buf_v);
        if(ret < 0){
            perror("QUERYBUF error: ");
            close(fd);
            return -1;
        }
        buf_a[i].lenth  = buf_v.length;
        buf_a[i].start  = mmap(NULL,buf_v.length,PROT_READ | PROT_WRITE,MAP_SHARED,fd,buf_v.m.offset);
        if(buf_a[i].start == MAP_FAILED){
            perror("mmap error: ");
            close(fd);
            return -1;
        }else{
            //cout<<buf_a[i].start<<endl;
        }
    }

    //关闭设备
    close(fd);
    return 0;
}