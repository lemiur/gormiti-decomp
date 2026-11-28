// Reference: SHSM src/revolution/hbm/nw4hbm/lyt/lyt_pane.cpp
// Reference: ThePlayerRolo/sdk_2009-12-11 source/homebuttonLib/nw4hbm/lyt/lyt_pane.cpp
// Reference: xbret/xenoblade libs/RVL_SDK/src/revolution/hbm/nw4hbm/lyt/lyt_pane.cpp
#include "nw4hbm/lyt/pane.h"

#include "nw4hbm/lyt/animation.h"
#include "nw4hbm/lyt/common.h"
#include "nw4hbm/lyt/drawInfo.h"
#include "nw4hbm/lyt/layout.h"
#include "nw4hbm/lyt/material.h"
#include "nw4hbm/lyt/types.h"
#include "nw4hbm/math/constants.h"
#include "nw4hbm/math/types.h"
#include "nw4hbm/ut/Color.h"
#include "nw4hbm/ut/LinkList.h"
#include "nw4hbm/ut/Rect.h"
#include "nw4hbm/ut/RuntimeTypeInfo.h"

#include <revolution/gx.h>
#include <revolution/mtx.h>

#include <string.h>

namespace {

using namespace nw4hbm;

// Mirrors a matrix about the X axis, for layouts drawn with Y pointing up.
void ReverseYAxis(math::MTX34* pMtx) {
    pMtx->_01 = -pMtx->_01;
    pMtx->_11 = -pMtx->_11;
    pMtx->_21 = -pMtx->_21;
}

} // namespace

namespace nw4hbm {
namespace lyt {

const ut::detail::RuntimeTypeInfo Pane::typeInfo(NULL);

namespace detail {

/*
 * PaneBase::PaneBase
 */
PaneBase::PaneBase() {} // no copy in retail (inlined)

/*
 * PaneBase::~PaneBase
 */
PaneBase::~PaneBase() {} // no copy in retail (inlined)

} // namespace detail

/*
 * Pane::Pane
 *
 * Default constructor (dead-stripped in retail; its 0.0f and 1.0f constants
 * remain at the start of .rodata).
 */
Pane::Pane() {
    Init();

    mBasePosition = 4;
    memset(mName, 0, sizeof(mName));
    memset(mUserData, 0, sizeof(mUserData));

    mTranslate = math::VEC3(0.0f, 0.0f, 0.0f);
    mRotate = math::VEC3(0.0f, 0.0f, 0.0f);
    mScale = math::VEC2(1.0f, 1.0f);
    mSize = Size(0.0f, 0.0f);
    mAlpha = ut::Color(255);
    mGlbAlpha = mAlpha;
    mFlag = 0;

    SetVisible(true);
} // no copy in retail (dead-stripped)

/*
 * Pane::Pane
 *
 * Builds the pane from its data block.
 */
// 0x80363860
Pane::Pane(const res::Pane* pBlock) {
    Init();

    mBasePosition = pBlock->basePosition;
    SetName(pBlock->name);
    SetUserData(pBlock->userData);
    mTranslate = pBlock->translate;
    mRotate = pBlock->rotate;
    mScale = pBlock->scale;
    mSize = pBlock->size;
    mAlpha = pBlock->alpha;
    mGlbAlpha = mAlpha;
    mFlag = pBlock->flag;
}

/*
 * Pane::Init
 */
void Pane::Init() {
    mpParent = NULL;
    mpMaterial = NULL;
    mbUserAllocated = false;
} // no copy in retail (inlined)

/*
 * Pane::~Pane
 *
 * Destroys the children and the material that the layout allocated; user-allocated ones are
 * only unlinked.
 */
// 0x80363980
Pane::~Pane() {
    NW4HBM_RANGE_FOR_NO_AUTO_INC(it, mChildList) {
        __typeof__(it) currIt = it++;

        mChildList.Erase(currIt);

        if (!currIt->IsUserAllocated()) {
            currIt->~Pane();
            Layout::FreeMemory(&(*currIt));
        }
    }

    UnbindAnimationSelf(NULL);

    if (mpMaterial && !mpMaterial->IsUserAllocated()) {
        mpMaterial->~Material();
        Layout::FreeMemory(mpMaterial);
    }
}

/*
 * Pane::SetName
 */
void Pane::SetName(const char* name) {
    strncpy(mName, name, sizeof(mName));
} // no copy in retail (inlined)

/*
 * Pane::SetUserData
 */
void Pane::SetUserData(const char* userData) {
    strncpy(mUserData, userData, sizeof(mUserData));
} // no copy in retail (inlined)

/*
 * Pane::AppendChild
 *
 * Adds `pChild` at the end of the child list.
 */
// 0x80363AC0
void Pane::AppendChild(Pane* pChild) {
    InsertChild(mChildList.GetEndIter(), pChild);
}

/*
 * Pane::InsertChild
 */
void Pane::InsertChild(LinkList::Iterator next, Pane* pChild) {
    mChildList.Insert(next, pChild);
    pChild->mpParent = this;
} // no copy in retail (inlined)

/*
 * Pane::GetPaneRect
 *
 * The pane's rectangle in its own coordinates; top and bottom are negated for a
 * view whose Y axis points up.
 */
// 0x80363B10
ut::Rect Pane::GetPaneRect(const DrawInfo& drawInfo) const {
    ut::Rect ret;
    math::VEC2 basePt = GetVtxPos();

    ret.left = basePt.x;
    ret.top = basePt.y;
    ret.right = ret.left + mSize.width;
    ret.bottom = ret.top + mSize.height;

    if (drawInfo.IsYAxisUp()) {
        ret.top = -ret.top;
        ret.bottom = -ret.bottom;
    }

    return ret;
}

/*
 * Pane::GetVtxColor
 *
 * A plain pane has no vertex colours: white.
 */
// 0x80363C70
ut::Color Pane::GetVtxColor(u32) const {
    return ut::Color::WHITE;
}

/*
 * Pane::SetVtxColor
 */
// 0x80363C80
void Pane::SetVtxColor(u32, ut::Color) {}

/*
 * Pane::GetColorElement
 *
 * Element 16 is the pane's alpha; the others are vertex colour elements.
 */
// 0x80363C90
u8 Pane::GetColorElement(u32 idx) const {
    switch (idx) {
    case 16:
        return mAlpha;

    default:
        return GetVtxColorElement(idx);
    }
}

/*
 * Pane::SetColorElement
 */
// 0x80363CC0
void Pane::SetColorElement(u32 idx, u8 value) {
    switch (idx) {
    case 16:
        mAlpha = value;
        break;

    default:
        SetVtxColorElement(idx, value);
        break;
    }
}

/*
 * Pane::GetVtxColorElement
 */
// 0x80363CF0
u8 Pane::GetVtxColorElement(u32) const {
    return 0xFF;
}

/*
 * Pane::SetVtxColorElement
 */
// 0x80363D00
void Pane::SetVtxColorElement(u32, u8) {}

/*
 * Pane::FindPaneByName
 *
 * Looks for the pane named `findName` here and, when `bRecursive`, among the descendants.
 */
// 0x80363D10
Pane* Pane::FindPaneByName(const char* findName, bool bRecursive) {
    if (detail::EqualsPaneName(mName, findName)) {
        return this;
    }

    if (bRecursive) {
        NW4HBM_RANGE_FOR(it, mChildList) {
            if (Pane* pPane = it->FindPaneByName(findName, true)) {
                return pPane;
            }
        }
    }

    return NULL;
}

/*
 * Pane::FindMaterialByName
 *
 * Looks for the material named `findName` on this pane and, when `bRecursive`, on the
 * descendants.
 */
// 0x80363DC0
Material* Pane::FindMaterialByName(const char* findName, bool bRecursive) {
    if (mpMaterial && detail::EqualsMaterialName(mpMaterial->GetName(), findName)) {
        return mpMaterial;
    }

    if (bRecursive) {
        NW4HBM_RANGE_FOR(it, mChildList) {
            if (Material* pMat = it->FindMaterialByName(findName, true)) {
                return pMat;
            }
        }
    }

    return NULL;
}

/*
 * Pane::CalculateMtx
 *
 * Builds the local matrix from scale, rotation and translation, concatenates it with the
 * parent's global matrix, and does the same for the children. A pane that fades its
 * children (BIT_INFLUENCED_ALPHA) scales the draw info's global alpha for their pass.
 */
// 0x80363E80
void Pane::CalculateMtx(const DrawInfo& drawInfo) {
    const f32 invAlpha = 1.0f / 255.0f;

    if (!detail::TestBit(mFlag, BIT_VISIBLE) && !drawInfo.IsInvisiblePaneCalculateMtx()) {
        return;
    }

    // Scoped as in the SDK source (its debug info shows these lexical blocks).
    {
        math::MTX34 mtx1;
        math::MTX34 mtx2;
        math::MTX34 rotateMtx;

        // Scoped as in the SDK source.
        {
            math::VEC2 scale(mScale);

            if (drawInfo.IsLocationAdjust() && detail::TestBit(mFlag, BIT_LOCATION_ADJUST)) {
                scale.x *= drawInfo.GetLocationAdjustScale().x;
                scale.y *= drawInfo.GetLocationAdjustScale().y;
            }

            MTXScale(mtx2, scale.x, scale.y, 1.0f);
        }

        MTXRotRad(rotateMtx, 'x', mRotate.x * math::convert::Deg2Rad);
        MTXConcat(rotateMtx, mtx2, mtx1);

        MTXRotRad(rotateMtx, 'y', mRotate.y * math::convert::Deg2Rad);
        MTXConcat(rotateMtx, mtx1, mtx2);

        MTXRotRad(rotateMtx, 'z', mRotate.z * math::convert::Deg2Rad);
        MTXConcat(rotateMtx, mtx2, mtx1);

        MTXTransApply(mtx1, mMtx, mTranslate.x, mTranslate.y, mTranslate.z);
    }

    if (mpParent) {
        math::MTX34Mult(&mGlbMtx, &mpParent->mGlbMtx, &mMtx);
    } else if (drawInfo.IsMultipleViewMtxOnDraw()) {
        mGlbMtx = mMtx;
    } else {
        math::MTX34Mult(&mGlbMtx, &drawInfo.GetViewMtx(), &mMtx);
    }

    if (drawInfo.IsInfluencedAlpha() && mpParent) {
        mGlbAlpha = mAlpha * drawInfo.GetGlobalAlpha();
    } else {
        mGlbAlpha = mAlpha;
    }

    f32 globalAlpha = drawInfo.GetGlobalAlpha();
    bool influencedAlpha = drawInfo.IsInfluencedAlpha();

    bool bModDrawInfo = detail::TestBit(mFlag, BIT_INFLUENCED_ALPHA) && mAlpha != 0xFF;

    if (bModDrawInfo) {
        DrawInfo& mutableDrawInfo = const_cast<DrawInfo&>(drawInfo);

        mutableDrawInfo.SetGlobalAlpha(globalAlpha * mAlpha * invAlpha);
        mutableDrawInfo.SetInfluencedAlpha(true);
    }

    CalculateMtxChild(drawInfo);

    if (bModDrawInfo) {
        DrawInfo& mutableDrawInfo = const_cast<DrawInfo&>(drawInfo);

        mutableDrawInfo.SetGlobalAlpha(globalAlpha);
        mutableDrawInfo.SetInfluencedAlpha(influencedAlpha);
    }
}

/*
 * Pane::CalculateMtxChild
 */
void Pane::CalculateMtxChild(const DrawInfo& drawInfo) {
    NW4HBM_RANGE_FOR(it, mChildList) {
        it->CalculateMtx(drawInfo);
    }
} // no copy in retail (inlined)

/*
 * Pane::Draw
 */
// 0x80364180
void Pane::Draw(const DrawInfo& drawInfo) {
    if (detail::TestBit(mFlag, BIT_VISIBLE)) {
        DrawSelf(drawInfo);

        NW4HBM_RANGE_FOR(it, mChildList) {
            it->Draw(drawInfo);
        }
    }
}

/*
 * Pane::DrawSelf
 *
 * Draws nothing, except that in debug draw mode a child pane outlines its rectangle in
 * green.
 */
// 0x80364210
void Pane::DrawSelf(const DrawInfo& drawInfo) {
    if (mpParent && drawInfo.IsDebugDrawMode()) {
        LoadMtx(drawInfo);
        detail::DrawLine(GetVtxPos(), mSize, 0x00FF00FF); // green (RGBA)
    }
}

/*
 * Pane::Animate
 */
// 0x80364360
void Pane::Animate(u32 option) {
    AnimateSelf(option);

    if (detail::TestBit(mFlag, BIT_VISIBLE) || !(option & 1)) {
        NW4HBM_RANGE_FOR(it, mChildList) {
            it->Animate(option);
        }
    }
}

/*
 * Pane::AnimateSelf
 *
 * Applies every enabled animation bound to the pane, then animates its material (an
 * invisible pane's material only when `option` bit 0 is clear).
 */
// 0x803643F0
void Pane::AnimateSelf(u32 option) {
    NW4HBM_RANGE_FOR(it, mAnimList) {
        if (it->IsEnable()) {
            AnimTransform* animTrans = it->GetAnimTransform();

            animTrans->Animate(it->GetIndex(), this);
        }
    }

    if ((detail::TestBit(mFlag, BIT_VISIBLE) || !(option & 1)) && mpMaterial) {
        mpMaterial->Animate();
    }
}

/*
 * Pane::BindAnimation
 */
// 0x803644B0
void Pane::BindAnimation(AnimTransform* pAnimTrans, bool bRecursive) {
    pAnimTrans->Bind(this, bRecursive);
}

/*
 * Pane::UnbindAnimation
 */
// 0x803644D0
void Pane::UnbindAnimation(AnimTransform* pAnimTrans, bool bRecursive) {
    UnbindAnimationSelf(pAnimTrans);

    if (bRecursive) {
        NW4HBM_RANGE_FOR(it, mChildList) {
            it->UnbindAnimation(pAnimTrans, bRecursive);
        }
    }
}

/*
 * Pane::UnbindAllAnimation
 */
// 0x80364560
void Pane::UnbindAllAnimation(bool bRecursive) {
    UnbindAnimation(NULL, bRecursive);
}

/*
 * Pane::UnbindAnimationSelf
 *
 * Unlinks `pAnimTrans` from the pane and its material; NULL unlinks every animation.
 */
// 0x80364580
void Pane::UnbindAnimationSelf(AnimTransform* pAnimTrans) {
    if (mpMaterial) {
        mpMaterial->UnbindAnimation(pAnimTrans);
    }

    NW4HBM_RANGE_FOR_NO_AUTO_INC(it, mAnimList) {
        __typeof__(it) currIt = it++;

        if (pAnimTrans == NULL || currIt->GetAnimTransform() == pAnimTrans) {
            mAnimList.Erase(currIt);
            currIt->Reset();
        }
    }
}

/*
 * Pane::AddAnimationLink
 */
// 0x80364620
void Pane::AddAnimationLink(AnimationLink* pAnimationLink) {
    mAnimList.PushBack(pAnimationLink);
}

/*
 * Pane::FindAnimationLink
 *
 * The link joining `pAnimTrans` to the pane, or failing that to its material.
 */
// 0x80364660
AnimationLink* Pane::FindAnimationLink(AnimTransform* pAnimTrans) {
    if (AnimationLink* ret = detail::FindAnimationLink(&mAnimList, pAnimTrans)) {
        return ret;
    }

    if (mpMaterial) {
        if (AnimationLink* ret = mpMaterial->FindAnimationLink(pAnimTrans)) {
            return ret;
        }
    }

    return NULL;
}

/*
 * Pane::SetAnimationEnable
 */
// 0x803646E0
void Pane::SetAnimationEnable(AnimTransform* pAnimTrans, bool bEnable, bool bRecursive) {
    if (AnimationLink* pAnimLink = detail::FindAnimationLink(&mAnimList, pAnimTrans)) {
        pAnimLink->SetEnable(bEnable);
    }

    if (mpMaterial) {
        mpMaterial->SetAnimationEnable(pAnimTrans, bEnable);
    }

    if (bRecursive) {
        NW4HBM_RANGE_FOR(it, mChildList) {
            it->SetAnimationEnable(pAnimTrans, bEnable, bRecursive);
        }
    }
}

/*
 * Pane::LoadMtx
 *
 * Loads the pane's global matrix (times the view matrix when that is applied per draw, and
 * mirrored for a Y-up view) as the current GX position matrix.
 */
// 0x803647A0
void Pane::LoadMtx(const DrawInfo& drawInfo) {
    math::MTX34 mtx;
    MtxPtr mtxPtr = NULL;

    if (drawInfo.IsMultipleViewMtxOnDraw()) {
        math::MTX34Mult(&mtx, &drawInfo.GetViewMtx(), &mGlbMtx);

        if (drawInfo.IsYAxisUp()) {
            ReverseYAxis(&mtx);
        }

        mtxPtr = mtx;
    } else if (drawInfo.IsYAxisUp()) {
        math::MTX34Copy(&mtx, &mGlbMtx);
        ReverseYAxis(&mtx);
        mtxPtr = mtx;
    } else {
        mtxPtr = mGlbMtx;
    }

    GXLoadPosMtxImm(mtxPtr, 0);
    GXSetCurrentMtx(0);
}

/*
 * Pane::GetVtxPos
 *
 * Offset of the pane's top-left corner from its origin, which sits at the base position
 * (left, centre or right by mBasePosition % 3; top, centre or bottom by mBasePosition / 3).
 */
// 0x803648B0
math::VEC2 Pane::GetVtxPos() const {
    math::VEC2 basePt(0.0f, 0.0f);

    switch (mBasePosition % 3) {
    default:
    case 0:
        basePt.x = 0.0f;
        break;

    case 1:
        basePt.x = -mSize.width / 2.0f;
        break;

    case 2:
        basePt.x = -mSize.width;
        break;
    }

    switch (mBasePosition / 3) {
    default:
    case 0:
        basePt.y = 0.0f;
        break;

    case 1:
        basePt.y = -mSize.height / 2.0f;
        break;

    case 2:
        basePt.y = -mSize.height;
        break;
    }

    return basePt;
}

/*
 * Pane::GetMaterial
 */
// 0x80364990
Material* Pane::GetMaterial() const {
    return mpMaterial;
}

} // namespace lyt
} // namespace nw4hbm
