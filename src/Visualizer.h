#ifndef CANNY_EDGE_DETECTION_VISUALIZER_H
#define CANNY_EDGE_DETECTION_VISUALIZER_H
#include <cstdio>

#include "util.h"

class Visualizer {
public:
    explicit Visualizer(int width, int height);

    ~Visualizer();

    void display(const OutFrame &frame) const;

private:
    std::FILE *pipe;
};


#endif //CANNY_EDGE_DETECTION_VISUALIZER_H
