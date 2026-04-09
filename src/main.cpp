#include "Camera.h"
#include "Canny.h"
#include "Visualizer.h"
#include <vector>
#include <thread>

[[noreturn]] int main() {
    constexpr int WIDTH = 640;
    constexpr int HEIGHT = 480;
    constexpr int LOW_THRESHOLD = 50; // CHANGE THESE TO AFFECT EDGES ACCEPTANCE
    constexpr int HIGH_THRESHOLD = 75; // CHANGE THESE TO AFFECT EDGES ACCEPTANCE

    const Camera cam("/dev/video0", WIDTH, HEIGHT);
    const Canny canny(WIDTH, HEIGHT, LOW_THRESHOLD, HIGH_THRESHOLD);
    const Visualizer vis(WIDTH, HEIGHT);

    std::vector<std::thread> active_threads;

    while (true) {
        const Frame frame = cam.get_frame();

        // Create new thread for new frame
        active_threads.emplace_back([frame, &canny, &vis] {
            OutFrame frame_buf(WIDTH * HEIGHT);

            const auto out = canny.process_frame(frame);

            for (unsigned i = 0; i < out.size(); ++i)
                frame_buf[i] = static_cast<uint8_t>(out[i]);

            vis.display(frame_buf);
        });

        // Clean up finished threads
        std::erase_if(active_threads,
                      [](std::thread &t) {
                          if (t.joinable()) {
                              t.detach();
                              return true;
                          }
                          return false;
                      });
    }
}
