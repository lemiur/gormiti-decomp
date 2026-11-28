// Reference: SHSM src/revolution/hbm/nw4hbm/lyt/lyt_resourceAccessor.cpp
// Reference: ThePlayerRolo/sdk_2009-12-11 source/homebuttonLib/nw4hbm/lyt/lyt_resourceAccessor.cpp
#include "nw4hbm/lyt/resourceAccessor.h"

namespace nw4hbm {
namespace lyt {

// The destructor is defined before the constructor: retail has it first.

/*
 * ResourceAccessor::~ResourceAccessor
 */
// 0x80364F10
ResourceAccessor::~ResourceAccessor() {}

/*
 * ResourceAccessor::ResourceAccessor
 */
// 0x80364F50
ResourceAccessor::ResourceAccessor() {}

/*
 * ResourceAccessor::GetFont
 *
 * The base accessor holds no fonts.
 */
// 0x80364F60
ut::Font* ResourceAccessor::GetFont(const char* name) {
    return NULL;
}

} // namespace lyt
} // namespace nw4hbm
