// Reference: SHSM src/rwsdk/tool/slerp/rtslerp.c
// Parked (NonMatching): RtQuatSetupSlerpCache differs in rwACosFMacro by register allocation only. Declaring the
// macro's floats in the order the DWARF records them (z, p, q, r, w, s, c, df) makes it exact, but drops the
// Matching hanim stdkey (RpHAnimKeyFrameInterpolate, RpHAnimKeyFrameBlend) to 95%: stdkey differs elsewhere.
// Unit name and boundary: Gormiti link map (RtSlerp.a rtslerp.obj)
// Names, locals and statement order: Gormiti link map and DWARF (RtSlerp.a rtslerp.obj).
/*
 * rtslerp.c: the slerp toolkit. It interpolates between two matrices along the rotation that
 * takes the first to the second. RtSlerpSetLerp and RtQuatSetupSlerpArgandCache have no copy in
 * retail (dead-stripped). The toolkit's error records carry rwID_SLERPPLUGIN (0x183).
 */
#include <libs/Spirit/Graphics/src/RwCore/plcore/badevice.h>
#include <libs/Spirit/Graphics/include/wii/rpcriter.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/bamatrix.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/bamemory.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/bavector.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/rwfdlibm.h>
#include <libs/Spirit/Graphics/tool/slerp/rtslerp.h>

#define rwPLUGIN_ID rwID_SLERPPLUGIN
#include <libs/Spirit/Graphics/include/wii/rpdbgerr.h>

/* A rotation of this many degrees or more is interpolated as a rotation; less, as a linear blend. Name invented. */
#define rtSLERPMINANGLE 2.0f

/*
 * ==================== RtSlerpCreate ====================
 * Allocates a slerp and creates the matrices its mask does not reference.
 */
RtSlerp* RtSlerpCreate(RwInt32 nMatRefMask) {
    RtSlerp* spSlerp;

    spSlerp = (RtSlerp*)RwMalloc(sizeof(RtSlerp), rwMEMHINTDUR_EVENT | rwPLUGIN_ID);
    if (spSlerp == NULL) {
        RWERROR((E_RW_NOMEM, sizeof(RtSlerp)));
        return NULL;
    }

    spSlerp->matRefMask = nMatRefMask;

    if (nMatRefMask & rtSLERPREFSTARTMAT) {
        spSlerp->startMat = NULL;
    } else {
        spSlerp->startMat = RwMatrixCreate();
    }

    if (spSlerp->matRefMask & rtSLERPREFENDMAT) {
        spSlerp->endMat = NULL;
    } else {
        spSlerp->endMat = RwMatrixCreate();
    }

    return spSlerp;
} // 0x802E94D8

/*
 * ==================== RtSlerpInitialize ====================
 * Takes (or copies) the two matrices, then finds the rotation between them: the end matrix
 * relative to the start one, as an axis and an angle.
 */
RtSlerp* RtSlerpInitialize(RtSlerp* spSlerp, RwMatrix* startMat, RwMatrix* endMat) {
    RwV3d vCentre;
    RwMatrix mScratch;

    RwMatrixSetIdentity(&mScratch);

    if (spSlerp->matRefMask & rtSLERPREFSTARTMAT) {
        spSlerp->startMat = startMat;
    } else {
        RwMatrixCopy(spSlerp->startMat, startMat);
    }

    if (spSlerp->matRefMask & rtSLERPREFENDMAT) {
        spSlerp->endMat = endMat;
    } else {
        RwMatrixCopy(spSlerp->endMat, endMat);
    }

    RwMatrixInvert(&mScratch, spSlerp->startMat);
    RwMatrixTransform(&mScratch, spSlerp->endMat, rwCOMBINEPOSTCONCAT);
    RwMatrixQueryRotate(&mScratch, &spSlerp->axis, &spSlerp->angle, &vCentre);
    spSlerp->useLerp = spSlerp->angle < rtSLERPMINANGLE;

    return spSlerp;
} // 0x802E95A4

/*
 * ==================== RtSlerpDestroy ====================
 * Destroys the matrices the slerp owns, then the slerp.
 */
void RtSlerpDestroy(RtSlerp* spSlerp) {
    if (!(spSlerp->matRefMask & rtSLERPREFSTARTMAT)) {
        RwMatrixDestroy(spSlerp->startMat);
    }

    if (!(spSlerp->matRefMask & rtSLERPREFENDMAT)) {
        RwMatrixDestroy(spSlerp->endMat);
    }

    RwFree(spSlerp);
} // 0x802E9790

/*
 * ==================== RtSlerpGetMatrix ====================
 * Sets mpResultMat to the interpolation nDelta of the way from the start to the end matrix: the
 * start matrix at or below 0, the end matrix at or above 1. A small rotation blends the two
 * matrices and renormalises the result; a larger one rotates the start matrix about the axis by
 * the scaled angle and blends the positions.
 */
RwMatrix* RtSlerpGetMatrix(RtSlerp* spSlerp, RwMatrix* mpResultMat, RwReal nDelta) {
    if (nDelta <= 0.0f) {
        if (mpResultMat != spSlerp->startMat) {
            RwMatrixCopy(mpResultMat, spSlerp->startMat);
        }
        return mpResultMat;
    }

    if (nDelta >= 1.0f) {
        if (mpResultMat != spSlerp->endMat) {
            RwMatrixCopy(mpResultMat, spSlerp->endMat);
        }
        return mpResultMat;
    }

    if (spSlerp->useLerp) {
        RwMatrix mLerpMat;

        RwMatrixSetIdentity(&mLerpMat);
        RwV3dSubMacro(&mLerpMat.right, &spSlerp->endMat->right, &spSlerp->startMat->right);
        RwV3dSubMacro(&mLerpMat.up, &spSlerp->endMat->up, &spSlerp->startMat->up);
        RwV3dSubMacro(&mLerpMat.at, &spSlerp->endMat->at, &spSlerp->startMat->at);
        RwV3dSubMacro(&mLerpMat.pos, &spSlerp->endMat->pos, &spSlerp->startMat->pos);
        RwV3dScaleMacro(&mLerpMat.right, &mLerpMat.right, nDelta);
        RwV3dScaleMacro(&mLerpMat.up, &mLerpMat.up, nDelta);
        RwV3dScaleMacro(&mLerpMat.at, &mLerpMat.at, nDelta);
        RwV3dScaleMacro(&mLerpMat.pos, &mLerpMat.pos, nDelta);

        RwV3dAddMacro(&mpResultMat->right, &spSlerp->startMat->right, &mLerpMat.right);
        RwV3dAddMacro(&mpResultMat->up, &spSlerp->startMat->up, &mLerpMat.up);
        RwV3dAddMacro(&mpResultMat->at, &spSlerp->startMat->at, &mLerpMat.at);
        RwV3dAddMacro(&mpResultMat->pos, &spSlerp->startMat->pos, &mLerpMat.pos);

        RwV3dNormalize(&mpResultMat->right, &mpResultMat->right);
        RwV3dNormalize(&mpResultMat->up, &mpResultMat->up);
        RwV3dNormalize(&mpResultMat->at, &mpResultMat->at);
    } else {
        RwV3d vStartPos;
        RwV3d vEndPos;

        vStartPos = spSlerp->startMat->pos;
        vEndPos = spSlerp->endMat->pos;

        RwMatrixCopy(mpResultMat, spSlerp->startMat);
        mpResultMat->pos.x = 0.0f;
        mpResultMat->pos.y = 0.0f;
        mpResultMat->pos.z = 0.0f;

        RwMatrixRotate(mpResultMat, &spSlerp->axis, spSlerp->angle * nDelta, rwCOMBINEPOSTCONCAT);

        RwV3dSubMacro(&mpResultMat->pos, &vEndPos, &vStartPos);
        RwV3dScaleMacro(&mpResultMat->pos, &mpResultMat->pos, nDelta);
        RwV3dAddMacro(&mpResultMat->pos, &mpResultMat->pos, &vStartPos);
    }

    return mpResultMat;
} // 0x802E97F4

/*
 * ==================== RtQuatSetupSlerpCache ====================
 * Precomputes the shortest-arc quaternion slerp parameters between qpFrom and qpTo into sCache.
 */
void RtQuatSetupSlerpCache(RtQuat* qpFrom, RtQuat* qpTo, RtQuatSlerpCache* sCache) {
    RwReal cosOm;
    RwBool obtuseOm;

    sCache->raFrom = *qpFrom;

    cosOm = RwV3dDotProductMacro(&qpFrom->imag, &qpTo->imag) + qpFrom->real * qpTo->real;
    obtuseOm = cosOm < 0.0f;
    if (obtuseOm) {
        cosOm = (cosOm < -1.0f) ? 1.0f : -cosOm;
        sCache->raTo.real = -qpTo->real;
        RwV3dNegateMacro(&sCache->raTo.imag, &qpTo->imag);
    } else {
        cosOm = (cosOm > 1.0f) ? 1.0f : cosOm;
        sCache->raTo = *qpTo;
    }

    rwACosFMacro(sCache->omega, cosOm);

    sCache->nearlyZeroOm = cosOm >= 0.99999f;
    if (!sCache->nearlyZeroOm) {
        RwReal omega;
        RwReal cosecOm;

        omega = sCache->omega;
        rwKernelSinFMacro(cosecOm, omega);
        cosecOm = 1.0f / cosecOm;

        sCache->raFrom.real *= cosecOm;
        RwV3dScaleMacro(&sCache->raFrom.imag, &sCache->raFrom.imag, cosecOm);
        sCache->raTo.real *= cosecOm;
        RwV3dScaleMacro(&sCache->raTo.imag, &sCache->raTo.imag, cosecOm);
    }
} // 0x802E9CD4
