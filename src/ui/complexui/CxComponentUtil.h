#ifndef UNISCOPE_COMPLEXUI_CX_COMPONENT_UTIL_H
#define UNISCOPE_COMPLEXUI_CX_COMPONENT_UTIL_H

#include "CxComponent.h"

#include <vector>

namespace uniscope::complexui {

// Back-to-front paint order (lower layer first).
void sortComponentsForPaint(std::vector<CxComponent*>& components);

// Front-to-back hit test order (higher layer first).
void sortComponentsForHitTest(std::vector<CxComponent*>& components);

// Returns the index of the highest-layer component that contains the point.
int findTopmostHitIndex(const CxComponent* const* components, int count, d2::Vec2 point);

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
