// draw.h - draws one frame of the GUI and handles clicks on its buttons.
#ifndef DRAW_H
#define DRAW_H

#include "app.h"
#include "canvas.h"

// Mouse state for this frame, in logical pixels.
struct Input {
    float mx = -1, my = -1;
    bool down = false;      // left button held
    bool clicked = false;   // left button pressed this frame
    bool rclicked = false;  // right button pressed this frame
};

// W x H is the logical size of the window.
void drawFrame(App& app, Canvas& c, const Input& in, float W, float H);

#endif
