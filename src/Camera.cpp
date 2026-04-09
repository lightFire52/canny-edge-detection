#include "Camera.h"

#include <cstring>
#include <unistd.h>
#include <linux/v4l2-common.h>
#include <linux/v4l2-controls.h>
#include <linux/videodev2.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <iostream>

Camera::Camera(const std::string &device, const int width, const int height) {
    fd = open(device.c_str(), O_RDWR);

    if (fd == -1) {
        std::cerr << "Can't open device" << "\n";
        std::exit(1);
    }

    v4l2_capability capability;
    if (ioctl(fd, VIDIOC_QUERYCAP, &capability) == -1) {
        std::cerr << "Can't get device capabilities";
        std::exit(1);
    }

    v4l2_format format = {};
    format.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    format.fmt.pix.width = width;
    format.fmt.pix.height = height;
    format.fmt.pix.pixelformat = V4L2_PIX_FMT_YUYV;

    if (ioctl(fd, VIDIOC_S_FMT, &format) == -1) {
        std::cerr << "Invalid Format";
        std::exit(1);
    }

    v4l2_requestbuffers req_buf = {};
    req_buf.count = 1;
    req_buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    req_buf.memory = V4L2_MEMORY_MMAP;

    if (ioctl(fd, VIDIOC_REQBUFS, &req_buf) == -1) {
        std::cerr << "Invalid request buffer" << "\n";
        std::exit(1);
    }

    v4l2_buffer queryBuf = {};
    queryBuf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    queryBuf.memory = V4L2_MEMORY_MMAP;
    queryBuf.index = 0;

    if (ioctl(fd, VIDIOC_QUERYBUF, &queryBuf) == -1) {
        std::cerr << "Invalid query buffer" << "\n";
        std::exit(1);
    }

    frame_buf.length = queryBuf.length;
    frame_buf.start = mmap(nullptr, queryBuf.length, PROT_READ | PROT_WRITE,MAP_SHARED, fd, queryBuf.m.offset);

    if (frame_buf.start == MAP_FAILED) {
        std::cerr << "Can't map query buffer" << "\n";
        std::exit(1);
    }

    if (ioctl(fd, VIDIOC_QBUF, &queryBuf) == -1) {
        std::cerr << "Invalid query buffer" << "\n";
        std::exit(1);
    }

    int t = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    if (ioctl(fd, VIDIOC_STREAMON, &t) == -1) {
        std::cerr << "Can't start stream" << "\n";
        std::exit(1);
    }
}

Frame Camera::get_frame() const {
    v4l2_buffer buffer = {};
    buffer.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    buffer.memory = V4L2_MEMORY_MMAP;

    if (ioctl(this->fd, VIDIOC_DQBUF, &buffer) == -1) {
        std::cerr << "Can't dequeue frame" << "\n";
        return {};
    }

    Frame frame(this->frame_buf.length);

    const auto raw = static_cast<const uint8_t *>(this->frame_buf.start);

    for (unsigned i = 0; i < this->frame_buf.length; ++i) frame[i] = static_cast<int16_t>(raw[i]);

    // std::memcpy(frame.data(), this->frame_buf.start, this->frame_buf.length);

    if (ioctl(this->fd, VIDIOC_QBUF, &buffer) == -1) {
        std::cerr << "Can't request frame" << "\n";
        return {};
    }

    return frame;
}

Camera::~Camera() {
    int t = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    if (ioctl(this->fd, VIDIOC_STREAMOFF, &t)) {
        std::cerr << "Can't end stream" << "\n";
    }

    if (this->frame_buf.start != nullptr && this->frame_buf.start != MAP_FAILED) {
        munmap(this->frame_buf.start, this->frame_buf.length);
    }

    if (close(fd) == -1) {
        std::cerr << "Can't close device" << "\n";
    }

    fd = -1;
}
