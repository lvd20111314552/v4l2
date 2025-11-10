#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <iostream>

#include <linux/videodev2.h>
#include "sys/mman.h"
#include <sys/poll.h>

using namespace std;

// 申请缓冲区数量
#define BUFFER_NUM 4

struct buf_app
{
    void *start;
    int lenth;
};

int main()
{
    // 打开设备
    //cout<<"打开设备"<<endl;
    int fd = open("/dev/video0", O_RDWR | O_NONBLOCK);
    if (fd == -1)
    {
        perror("open video error");
        return -1;
    }
    

    // 设置视频捕获的格式
    //cout<<"设置视频捕获的格式"<<endl;
    int ret;
    v4l2_format fmt;
    fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    fmt.fmt.pix.height = 720;
    fmt.fmt.pix.width = 1280;
    fmt.fmt.pix.field = V4L2_FIELD_NONE;
    fmt.fmt.pix.pixelformat = V4L2_PIX_FMT_MJPEG;
    ret = ioctl(fd, VIDIOC_S_FMT, &fmt);
    if (ret < 0)
    {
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

    // 向驱动申请缓冲区
    //cout<<"向驱动申请缓冲区"<<endl;
    v4l2_requestbuffers req;
    memset(&req, 0, sizeof(req));
    req.count = BUFFER_NUM;
    req.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    req.memory = V4L2_MEMORY_MMAP;
    ret = ioctl(fd, VIDIOC_REQBUFS, &req);
    if (ret < 0)
    {
        perror("requestbuffers set error: ");
        close(fd);
        return -1;
    }

    // 内存映射
    //cout<<"内存映射"<<endl;
    buf_app *buf_a;
    buf_a = static_cast<buf_app *>(calloc(BUFFER_NUM, sizeof(*buf_a)));
    if (buf_a == NULL)
    {
        perror("calloc buf_a error: ");
        close(fd);
        return -1;
    }

    v4l2_buffer buf_v;
    for (int i = 0; i < BUFFER_NUM; i++)
    {
        memset(&buf_v, 0, sizeof(buf_v));
        buf_v.index = i;
        buf_v.memory = V4L2_MEMORY_MMAP;
        buf_v.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        ret = ioctl(fd, VIDIOC_QUERYBUF, &buf_v);
        if (ret < 0)
        {
            perror("QUERYBUF error: ");
            close(fd);
            return -1;
        }
        buf_a[i].lenth = buf_v.length;
        buf_a[i].start = mmap(NULL, buf_v.length, PROT_READ | PROT_WRITE, MAP_SHARED, fd, buf_v.m.offset);
        if (buf_a[i].start == MAP_FAILED)
        {
            perror("mmap error: ");
            close(fd);
            return -1;
        }
        // else{
        // cout<<buf_a[i].start<<endl;
        //}
    }

    // 将所有的缓冲区放入队列
    //cout<<"将所有的缓冲区放入队列"<<endl;
    v4l2_buffer buf;
    for (int i = 0; i < BUFFER_NUM; i++)
    {
        memset(&buf, 0, sizeof(buf));
        buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        buf.memory = V4L2_MEMORY_MMAP;
        buf.index = i;
        ret = ioctl(fd, VIDIOC_QBUF, &buf);
        if (ret == -1)
        {
            perror("queue buf error: ");
            free(buf_a);
            buf_a = nullptr;
            close(fd);
            return -1;
        }
    }

    // 启动视频流传输
    //cout<<"启动视频流传输"<<endl;
    v4l2_buf_type type;
    type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    ret = ioctl(fd, VIDIOC_STREAMON, &type);
    if (ret == -1)
    {
        perror("Start Capture error: ");
        free(buf_a);
        buf_a = nullptr;
        close(fd);
        return -1;
    }

    // 处理视频流
    //cout<<"处理视频流"<<endl;
    while(1){
        pollfd poll_fds[1];
        poll_fds[0].fd=fd;
        poll_fds[0].events=POLLIN;

        for (int i = 0; i < BUFFER_NUM; i++){
            //取出缓冲区数据
            //cout<<"取出缓冲区数据"<<endl;
            poll(poll_fds,1,5000);
            v4l2_buffer buf;
            memset(&buf, 0, sizeof(buf));
            buf.index=i;
            buf.memory=V4L2_MEMORY_MMAP;
            buf.type=V4L2_BUF_TYPE_VIDEO_CAPTURE;
            ret=ioctl(fd,VIDIOC_DQBUF,&buf);
            if(ret==-1){
                perror("dequeue buf error: ");
                free(buf_a);
                buf_a = nullptr;
                close(fd);
                return -1;
            }
            //将取出的数据写入文件中以便访问
            //cout<<"将取出的数据写入文件中以便访问"<<endl;

            char filename[20];
            snprintf(filename,sizeof(filename),"frame-%d.jpg",buf.index);
            FILE* file;
            file = fopen(filename,"wb");
            if(file != NULL){
                fwrite(buf_a[buf.index].start,buf.bytesused,1,file);
                fclose(file);
                cout<<"picture saved as "<<filename<<endl;
            }
            else{
                perror("picture save error: ");
                fclose(file);
                free(buf_a);
                buf_a = nullptr;
                close(fd);
                return -1;
            }
            //将取出数据的缓冲区里再次加入数据
            //cout<<"将取出数据的缓冲区里再次加入数据"<<endl;
            ret=ioctl(fd,VIDIOC_QBUF,&buf);
            if(ret==-1){
                perror("queue buf error: ");
                fclose(file);
                free(buf_a);
                buf_a = nullptr;
                close(fd);
                return -1;
            }
        }
    }

    // 关闭视频流传输
    //cout<<"关闭视频流传输"<<endl;
    type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    ret = ioctl(fd, VIDIOC_STREAMOFF, &type);
    if (ret == -1)
    {
        perror("Stop Capture error: ");
        free(buf_a);
        buf_a = nullptr;
        close(fd);
        return -1;
    }
    // 回收资源
    //cout<<"回收资源"<<endl;
    for(int i=0;i<BUFFER_NUM;i++){
        munmap(buf_a[i].start,buf_a[i].lenth);
    }
    free(buf_a);
    buf_a=nullptr;
    close(fd);
    return 0;
}