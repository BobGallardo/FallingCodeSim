// Keeps a copy of what is drawn on the LED panels so a web page can show it.
//
// The LED library can't read pixels back, so MirrorCanvas sits between the drawing code
// and the library's canvas: every pixel goes to the panels and also into a copy. Besides
// the color, the copy remembers which part of the screen drew each pixel (rain, callsign,
// ...) and how bright it was, so the page can show the same frame with other colors before
// anyone changes the real display.
//
// This file, web.h and web.cpp are the same in FallingCodeSim and the flight tracker;
// colors.h holds each app's own colors and roles.
#pragma once

#include "canvas.h"
#include "colors.h"

#include <algorithm>
#include <cstdint>
#include <mutex>
#include <vector>

class MirrorCanvas : public rgb_matrix::Canvas {
public:
    MirrorCanvas(int width, int height)
        : w_(width), h_(height), pixels_(width * height * 3, 0), roles_(width * height * 2, 0) {}

    void setTarget(rgb_matrix::Canvas *target) { target_ = target; }

    // Pixels drawn from now on belong to this role, at this brightness of its color (0-255).
    void mark(Role role, uint8_t level = 255) { role_ = role; level_ = level; }

    int width() const override { return w_; }
    int height() const override { return h_; }

    void SetPixel(int x, int y, uint8_t r, uint8_t g, uint8_t b) override {
        if (target_) target_->SetPixel(x, y, r, g, b);
        if (x < 0 || y < 0 || x >= w_ || y >= h_) return;
        int i = y * w_ + x;
        uint8_t *p = &pixels_[i * 3];
        p[0] = r; p[1] = g; p[2] = b;
        roles_[i * 2] = role_;
        roles_[i * 2 + 1] = level_;
    }
    void Clear() override { Fill(0, 0, 0); }
    void Fill(uint8_t r, uint8_t g, uint8_t b) override {
        if (target_) target_->Fill(r, g, b);
        for (size_t i = 0; i < pixels_.size(); i += 3) {
            pixels_[i] = r; pixels_[i + 1] = g; pixels_[i + 2] = b;
        }
        std::fill(roles_.begin(), roles_.end(), 0);
    }

    const std::vector<uint8_t> &pixels() const { return pixels_; }
    const std::vector<uint8_t> &roles() const { return roles_; }

private:
    int w_, h_;
    rgb_matrix::Canvas *target_ = nullptr;
    std::vector<uint8_t> pixels_;   // RGB, row by row
    std::vector<uint8_t> roles_;    // Role and level for each pixel, row by row
    Role role_ = kRoleOff;
    uint8_t level_ = 255;
};

// Marks what the next pixels are, if the canvas is a mirror. Does nothing otherwise.
inline void markRole(rgb_matrix::Canvas *c, Role role, uint8_t level = 255) {
    if (auto *m = dynamic_cast<MirrorCanvas *>(c)) m->mark(role, level);
}

// The latest finished frame, shared between the drawing loop and the web server.
struct FrameStore {
    std::mutex lock;
    int width = 0, height = 0;
    std::vector<uint8_t> pixels;    // RGB
    std::vector<uint8_t> roles;     // Role and level
    Colors colors;                  // Colors the frame was drawn with

    void publish(const MirrorCanvas &c, const Colors &drawnWith) {
        std::lock_guard<std::mutex> g(lock);
        width = c.width();
        height = c.height();
        pixels = c.pixels();
        roles = c.roles();
        colors = drawnWith;
    }
};
