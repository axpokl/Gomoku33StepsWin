#pragma once
#include "compact.hpp"
#include "../v124sym/symmetry.hpp"
#include "../v124close/close.hpp"

// The opening comparison table is keyed to the unmodified compressed book.
// Load it before the validated patches. All tests share this application order.
inline void applyPublished(Book& dst){
 applyCorners(dst);
 applySymmetry124(dst);
 applyClose124(dst);
}
