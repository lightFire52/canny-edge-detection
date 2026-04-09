#include "Canny.h"

#include <algorithm>
#include <cmath>
#include <future>

Canny::Canny(const int width, const int height, const int low_threshold, const int high_threshold)
    : width(width), height(height), low_threshold(low_threshold), high_threshold(high_threshold) {
}

Frame Canny::process_frame(const Frame &input_frame) const {
    // Convert yuyv frame to grayscale
    const Frame &gray = convert_to_grayscale(input_frame);

    // Perform gaussian blur with proper kernel.
    const Frame &gaussian_blur = convolution(gray, gaussian_kernel);

    // Perform sobel operator on the blurred frame.
    const auto &[sobel_frame, sobel_dir] = sobel(gaussian_blur);

    // Perform non-maximum suppression
    const Frame &thinned_edges = non_maximum_suppression(sobel_frame, sobel_dir);

    // Perform double thresholding
    const Frame &thresholded = double_threshold(thinned_edges, this->low_threshold, this->high_threshold);

    // Perform hysteresis
    return hysteresis(thresholded, sobel_dir);
    // return thinned_edges;
    // return thresholded;
}

Frame Canny::convert_to_grayscale(const Frame &input_frame) const {
    // https://en.wikipedia.org/wiki/YCbCr
    // YUYV has 4 values per pixel, we only need the Y values because they correspond to luminance/brightness.
    Frame out(input_frame.size() / 2);

    // Only reads the Y values from the input and  maps them to the output vector which is half the size.
    for (unsigned i = 0, j = 0; i < input_frame.size(); i += 2, ++j)
        out[j] = input_frame[i];

    return out;
}

//TODO: Read into separable convolutions
Frame Canny::convolution(const Frame &input_frame, const Kernel &kernel) const {
    Frame out(input_frame.size(), 0);

    //TODO: Unnecessary calculation, move to constructor
    //TODO: Flatten kernel 2d array to 1d array
    double kernelSum = 0.0;

    for (unsigned i = 0; i < kernel.size(); ++i) {
        for (unsigned j = 0; j < kernel.size(); ++j) {
            kernelSum += kernel[i][j];
        }
    }

    // Avoid divide by zero
    const double mult = kernelSum == 0.0 ? 1.0 : 1.0 / kernelSum;

    // Start from middle cell and find distance to the array bound
    const int kernel_radius = static_cast<int>(kernel.size()) / 2;

    // I'm currently ignoring the edges, so I start iterating at the kernel radius, so I dont have to worry about the kernel going out of bounds.
    for (int y = kernel_radius; y < this->height - kernel_radius; ++y) {
        for (int x = kernel_radius; x < this->width - kernel_radius; ++x) {
            double sum = 0.0;

            //TODO: Look into loop unrolling
            for (int kernel_x = 0; kernel_x < kernel.size(); ++kernel_x) {
                for (int kernel_y = 0; kernel_y < kernel.size(); ++kernel_y) {
                    // Get pixels from frame
                    const int pixel_y = y + (kernel_y - kernel_radius);
                    const int pixel_x = x + (kernel_x - kernel_radius);

                    // Logic to get correct idx in flattened array
                    const int pixel_idx = pixel_y * this->width + pixel_x;

                    //TODO: Change kernel to flattened array
                    sum += input_frame[pixel_idx] * kernel[kernel_y][kernel_x];
                }
            }

            // Same logic from above
            const int out_idx = y * this->width + x;
            // Cast to 16 bit integer
            out[out_idx] = static_cast<int16_t>(sum * mult);
        }
    }

    return out;
}

//Needs to return angle vector for double thresholding
std::pair<Frame, std::vector<double> > Canny::sobel(const Frame &input_frame) const {
    // Do frame_x and frame_y computations in parallel
    // We only create one additional thread to do the x computation to save a bit on the overhead fo thread creation.
    auto f_frame_x = std::async(std::launch::async, &Canny::convolution, this, std::cref(input_frame),
                                std::cref(sobel_kernel_x));

    const Frame frame_y = convolution(input_frame, sobel_kernel_y); // Main thread handles y
    const Frame frame_x = f_frame_x.get(); // Halts program until frame_x is done

    Frame mag(input_frame.size()); // Sobel frame
    std::vector<double> dir(input_frame.size()); // Direction vector for double thresholding

    for (unsigned i = 0; i < input_frame.size(); ++i) {
        // Use alpha max + min beta algorithm to do magnitude approximation
        // https://www.embedded.com/digital-signal-pr  ocessing-tricks-high-speed-vector-magnitude-approximation/
        const int16_t abs_x = std::abs(frame_x[i]);
        const int16_t abs_y = std::abs(frame_y[i]);
        const int16_t max = std::max(abs_x, abs_y);
        const int16_t min = std::min(abs_x, abs_y);

        // alpha = 1 , beta = 0.5
        // Max + (Min / 2)
        const int magnitude = max + (min >> 1);

        // Clamp values so they fit in a u8
        mag[i] = clamp(magnitude, 0, 255);

        //TODO: Fix this so it works according to the wikipedia
        // Currently this uses a atan2() calculation, but this can be made more efficient by rounding the angles to 0, 45, 90, 180 as mentioned on the wikipedia page.
        dir[i] = std::atan2(frame_y[i], frame_x[i]);
    }

    return std::make_pair(mag, dir);
}

Frame Canny::non_maximum_suppression(const Frame &magnitude, const std::vector<double> &direction) const {
    Frame output(magnitude.size(), 0);

    for (int y = 1; y < height - 1; ++y) {
        for (int x = 1; x < width - 1; ++x) {
            const int idx = y * width + x;
            const double angle = direction[idx];
            const int16_t mag = magnitude[idx];

            // Round angle to nearest 45 degrees (0, 45, 90, 135)
            // Convert from radians to degrees: angle * 180 / PI
            // Then round to nearest 45-degree increment
            double angle_deg = angle * 180.0 / M_PI;
            if (angle_deg < 0) angle_deg += 180.0;

            // Determine which neighbors to compare based on gradient direction
            int neighbor1_idx, neighbor2_idx;

            if ((angle_deg >= 0 && angle_deg < 22.5) || (angle_deg >= 157.5 && angle_deg < 180)) {
                // Horizontal edge (0 degrees) - compare left and right
                neighbor1_idx = idx - 1; // left
                neighbor2_idx = idx + 1; // right
            } else if (angle_deg >= 22.5 && angle_deg < 67.5) {
                // Diagonal edge (45 degrees) - compare top-right and bottom-left
                neighbor1_idx = idx - width + 1; // top-right
                neighbor2_idx = idx + width - 1; // bottom-left
            } else if (angle_deg >= 67.5 && angle_deg < 112.5) {
                // Vertical edge (90 degrees) - compare top and bottom
                neighbor1_idx = idx - width; // top
                neighbor2_idx = idx + width; // bottom
            } else {
                // 112.5 to 157.5
                // Diagonal edge (135 degrees) - compare top-left and bottom-right
                neighbor1_idx = idx - width - 1; // top-left
                neighbor2_idx = idx + width + 1; // bottom-right
            }

            // Keep pixel only if it's the maximum along the gradient direction
            if (mag >= magnitude[neighbor1_idx] && mag >= magnitude[neighbor2_idx]) {
                output[idx] = mag; // Keep this edge pixel
            } else {
                output[idx] = 0; // Suppress
            }
        }
    }

    return output;
}

Frame Canny::double_threshold(const Frame &input_frame, const int low_threshold, const int high_threshold) const {
    Frame output(input_frame.size());

    for (unsigned i = 0; i < input_frame.size(); ++i) {
        if (const int16_t pixel = input_frame[i]; pixel >= high_threshold) {
            // Strong edge - definitely keep (mark as 255)
            output[i] = 255;
        } else if (pixel >= low_threshold) {
            // Weak edge - maybe keep (mark as 128 for now)
            output[i] = 128;
        } else {
            // Non-edge - discard (mark as 0)
            output[i] = 0;
        }
    }

    return output;
}

Frame Canny::hysteresis(const Frame &input_frame, const std::vector<double> &dir) const {
    Frame output = input_frame; // Start with the thresholded image

    // Keep connecting weak edges (128) to strong edges (255)
    bool changed = true;

    while (changed) {
        changed = false;

        for (int y = 1; y < height - 1; ++y) {
            for (int x = 1; x < width - 1; ++x) {
                // If this is a weak edge (128)
                if (const int idx = y * width + x; output[idx] == 128) {
                    // Check all 8 neighbors
                    bool has_strong_neighbor = false;

                    const int neighbors[8] = {
                        idx - width - 1, // top-left
                        idx - width, // top
                        idx - width + 1, // top-right
                        idx - 1, // left
                        idx + 1, // right
                        idx + width - 1, // bottom-left
                        idx + width, // bottom
                        idx + width + 1 // bottom-right
                    };

                    for (const int neighbor_idx: neighbors) {
                        if (output[neighbor_idx] == 255) {
                            // Strong edge
                            has_strong_neighbor = true;
                            break;
                        }
                    }

                    // If connected to a strong edge, promote this weak edge to strong
                    if (has_strong_neighbor) {
                        output[idx] = 255;
                        changed = true;
                    }
                }
            }
        }
    }

    // Remove any remaining weak edges
    for (short &i: output) {
        if (i == 128) {
            i = 0;
        }
    }

    return output;
}
