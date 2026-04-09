#include "Visualizer.h"

#include <iostream>

Visualizer::Visualizer(const int width, const int height) {
    const std::string command = "ffplay -f rawvideo -pixel_format gray -video_size " +
                                std::to_string(width) + "x" + std::to_string(height) +
                                " -framerate 30 -fflags nobuffer -flags low_delay -i -";

    this->pipe = popen(command.c_str(), "w");

    if (!pipe) {
        std::cerr << "Error: Could not open pipe to ffplay." << "\n";
        std::exit(1);
    }
}

void Visualizer::display(const OutFrame &frame) const {
    if (!pipe) return;
    fwrite(frame.data(), 1, frame.size(), pipe);
    fflush(pipe);
}

Visualizer::~Visualizer() {
    pclose(pipe);
}
