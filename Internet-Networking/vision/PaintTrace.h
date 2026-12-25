#ifndef VISION_PAINT_TRACE_H
#define VISION_PAINT_TRACE_H

class BRect;
class BView;
class BWindow;

// Temporary draw/thread trace for the left-pane leftover paint.
// UI sites log to /tmp/vision-thread.log. bad=1 means that site ran off
// the client window thread, or on it without holding the window lock.
void VisionPaintNoteWindow(BWindow* window);
void VisionPaintTrace(BView* view, const char* site, const BRect* update = 0);
void VisionPaintTraceOffWindow(const char* site);

#endif
