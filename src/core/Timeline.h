#pragma once

#include "ProjectModel.h"

#include <vector>

namespace Img2Gif {

/// Describes which images are visible at a given frame and how far through
/// their display or transition period we are.
struct FrameInfo {
    int   imageIndexA = -1;   ///< Primary (outgoing) image index
    int   imageIndexB = -1;   ///< Secondary (incoming) image, -1 if not in transition
    float progressA   = 0.0f; ///< Progress within image A's display [0, 1]
    float progressB   = 0.0f; ///< Progress within image B's appearance [0, 1]
    float transitionT = 0.0f; ///< Transition blend factor [0, 1] (0 = all A, 1 = all B)
    bool  inTransition = false;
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
        int   imageIndex;       ///< Index into the image list
        int   startFrame;       ///< First frame of this segment
        int   displayFrames;    ///< Frames of pure display (no transition)
        int   transitionFrames; ///< Frames where this image transitions to the next
    };

    std::vector<Segment> m_segments;
    int   m_totalFrames = 0;
    int   m_fps         = 15;
    bool  m_loop        = true;
};

} // namespace Img2Gif
