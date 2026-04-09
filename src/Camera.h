#pragma once
#include <string>
#include <vector>

#include "util.h"

#ifndef CANNY_EDGE_DETECTION_CAMERA_H
#define CANNY_EDGE_DETECTION_CAMERA_H

class Camera {
public:
    explicit Camera(const std::string &device, int width, int height);

    ~Camera();

    [[nodiscard]] Frame get_frame() const;

private:
    struct Buffer {
        void *start;
        size_t length;
    };

    int fd = -1;

    Buffer frame_buf = {nullptr, 0};
};

#endif //CANNY_EDGE_DETECTION_CAMERA_H
