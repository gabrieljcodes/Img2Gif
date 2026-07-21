#include "Timeline.h"

#include <algorithm>
#include <cmath>

namespace Img2Gif {

void Timeline::rebuild(const ProjectModel& model) {
    m_segments.clear();
    m_totalFrames = 0;
    m_fps  = model.fps();
    m_loop = model.loop();

    const auto& items = model.items();
    if (items.isEmpty()) return;

    const int displayFrames    = std::max(1, static_cast<int>(
        std::round(model.durationPerImage() * m_fps)));
    const int transitionFrames = std::max(0, static_cast<int>(
        std::round(model.transitionDuration() * m_fps)));

    int frame = 0;
    for (int i = 0; i < items.size(); ++i) {
        const auto& item = items[i];
        bool isLastItem = (i == items.size() - 1);
        int localTrans = (isLastItem && !m_loop) ? 0 : transitionFrames;

        if (item.isAnimation && !item.extractedFramePaths.isEmpty()) {
            int loops = std::max(1, item.loopCount);
            for (int l = 0; l < loops; ++l) {
                for (int j = 0; j < item.extractedFramePaths.size(); ++j) {
                    Segment seg;
                    seg.path = item.extractedFramePaths[j];
                    seg.startFrame = frame;
                    seg.displayFrames = 1;
                    
                    // Only the last frame of the last loop gets the outgoing transition
                    if (l == loops - 1 && j == item.extractedFramePaths.size() - 1) {
                        seg.transitionFrames = localTrans;
                    } else {
                        seg.transitionFrames = 0;
                    }
                    
                    m_segments.push_back(seg);
                    frame += seg.displayFrames + seg.transitionFrames;
                }
            }
        } else {
            Segment seg;
            seg.path = item.extractedFramePaths.isEmpty() ? item.originalPath : item.extractedFramePaths.first();
            seg.startFrame = frame;
            seg.displayFrames = displayFrames;
            seg.transitionFrames = localTrans;
            
            m_segments.push_back(seg);
            frame += seg.displayFrames + seg.transitionFrames;
        }
    }

    m_totalFrames = frame;
}

float Timeline::totalDuration() const {
    if (m_fps <= 0) return 0.0f;
    return static_cast<float>(m_totalFrames) / m_fps;
}

FrameInfo Timeline::frameInfo(int frameIndex) const {
    FrameInfo info;
    if (m_segments.empty()) return info;

    // Wrap for looping
    if (m_totalFrames > 0) {
        frameIndex = frameIndex % m_totalFrames;
        if (frameIndex < 0) frameIndex += m_totalFrames;
    }

    // Find the segment containing this frame
    for (size_t i = 0; i < m_segments.size(); ++i) {
        const auto& seg = m_segments[i];
        int segEnd = seg.startFrame + seg.displayFrames + seg.transitionFrames;

        if (frameIndex < segEnd || i == m_segments.size() - 1) {
            info.pathA = seg.path;
            
            // Calculate progress for A
            int incomingTransA = 0;
            if (i > 0) incomingTransA = m_segments[i-1].transitionFrames;
            else if (m_loop) incomingTransA = m_segments.back().transitionFrames;
            
            int totalFramesA = incomingTransA + seg.displayFrames + seg.transitionFrames;
            int framesVisibleA = incomingTransA + (frameIndex - seg.startFrame);
            
            info.progressA = static_cast<float>(framesVisibleA) / std::max(1, totalFramesA - 1);

            int localFrame = frameIndex - seg.startFrame;
            if (localFrame < seg.displayFrames) {
                // Pure display phase
                info.inTransition = false;
            } else {
                // Transition phase
                int transFrame = localFrame - seg.displayFrames;
                info.inTransition = true;
                info.transitionT  = (seg.transitionFrames > 1)
                    ? static_cast<float>(transFrame) / (seg.transitionFrames - 1)
                    : 1.0f;

                // Next image index (wrap around for loop)
                int nextIdx = static_cast<int>((i + 1) % m_segments.size());
                info.pathB = m_segments[nextIdx].path;
                
                // Calculate progress for B
                const auto& nextSeg = m_segments[nextIdx];
                int incomingTransB = seg.transitionFrames;
                int totalFramesB = incomingTransB + nextSeg.displayFrames + nextSeg.transitionFrames;
                int framesVisibleB = transFrame;
                
                info.progressB = static_cast<float>(framesVisibleB) / std::max(1, totalFramesB - 1);
            }
            break;
        }
    }

    return info;
}

} // namespace Img2Gif
