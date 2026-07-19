#pragma once

#include "ProjectModel.h"

#include <vector>

namespace Img2Gif {

/// Describes which images are visible at a given frame and how far through
/// their display or transition period we are.
struct FrameInfo {
    QString pathA;
    QString pathB;
    float progressA = 0.0f;
    float progressB = 0.0f;
    
    bool inTransition = false;
    float transitionT = 0.0f; // 0.0 -> 1.0 during transition
};

/// Computes the temporal layout of the animation.  Maps frame indices to
/// image indices and progress values, handling transition overlap windows.
class Timeline {
public:
    /// Rebuild the timeline from the current project settings.
    void rebuild(const ProjectModel& model);

    /// Total number of rendered frames.
    int totalFrames() const { return m_totalFrames; }

    /// Total duration in seconds.
    float totalDuration() const;

    /// Query which image(s) are active at a given frame index.
    FrameInfo frameInfo(int frameIndex) const;

private:
    /// Per-image segment (display + transition out).
    struct Segment {
        QString path;
        int startFrame;
        int displayFrames;
        int transitionFrames;
    };

    std::vector<Segment> m_segments;
    int   m_totalFrames = 0;
    int   m_fps         = 15;
    bool  m_loop        = true;
};

} // namespace Img2Gif
