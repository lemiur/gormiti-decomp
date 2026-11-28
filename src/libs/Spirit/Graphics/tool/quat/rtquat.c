// Reference: SHSM src/rwsdk/tool/quat/rtquat.c
// Reference: sigmaco/rwsrc-v3.7.0.2 misc/inc/rtquat.h (header only)
// Names, locals and statement order: Gormiti link map and DWARF (RtQuat.a rtquat.obj).
/*
 * rtquat.c: the quaternion toolkit. It converts a rotation matrix to a quaternion, rotates a
 * quaternion about an axis and queries the axis and angle of a quaternion. The toolkit's error
 * records carry rwID_QUATPLUGIN (0x195).
 */
#include <math.h>
#include <libs/Spirit/Graphics/include/wii/rpcriter.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/bamatrix.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/bavector.h>
#include <libs/Spirit/Graphics/tool/quat/rtquat.h>

#define rwPLUGIN_ID rwID_QUATPLUGIN
#include <libs/Spirit/Graphics/include/wii/rpdbgerr.h>

/*
 * ==================== QuatFromPositiveDiagMatrix ====================
 * Builds the quaternion from a matrix whose trace rTR is positive. Inlined into its only caller
 * at retail.
 * Name and locals: Gormiti link map and DWARF (RtQuat.a rtquat.obj).
 */
static RtQuat* QuatFromPositiveDiagMatrix(RtQuat* qpQuat, const RwMatrix* mpMatrix, RwReal rTR) {
    RwReal rS;

    rS = 1.0f + rTR;
    rS = _rwSqrt(rS);
    qpQuat->real = 0.5f * rS;
    rS = 0.5f / rS;
    qpQuat->imag.x = rS * (mpMatrix->up.z - mpMatrix->at.y);
    qpQuat->imag.y = rS * (mpMatrix->at.x - mpMatrix->right.z);
    qpQuat->imag.z = rS * (mpMatrix->right.y - mpMatrix->up.x);

    return qpQuat;
}

/*
 * ==================== QuatFromXDiagDomMatrix ====================
 * The matrix's trace is not positive and right.x is its largest diagonal element.
 * Name and local: Gormiti link map and DWARF (RtQuat.a rtquat.obj).
 */
static RtQuat* QuatFromXDiagDomMatrix(RtQuat* qpQuat, const RwMatrix* mpMatrix) {
    RwReal rS;

    rS = 1.0f + (mpMatrix->right.x - (mpMatrix->up.y + mpMatrix->at.z));
    rS = _rwSqrt(rS);
    qpQuat->imag.x = 0.5f * rS;
    rS = 0.5f / rS;
    qpQuat->real = rS * (mpMatrix->up.z - mpMatrix->at.y);
    qpQuat->imag.y = rS * (mpMatrix->right.y + mpMatrix->up.x);
    qpQuat->imag.z = rS * (mpMatrix->right.z + mpMatrix->at.x);

    return qpQuat;
} // 0x8034E9D4

/*
 * ==================== QuatFromYDiagDomMatrix ====================
 * The matrix's trace is not positive and up.y is its largest diagonal element.
 * Name and local: Gormiti link map and DWARF (RtQuat.a rtquat.obj).
 */
static RtQuat* QuatFromYDiagDomMatrix(RtQuat* qpQuat, const RwMatrix* mpMatrix) {
    RwReal rS;

    rS = 1.0f + (mpMatrix->up.y - (mpMatrix->at.z + mpMatrix->right.x));
    rS = _rwSqrt(rS);
    qpQuat->imag.y = 0.5f * rS;
    rS = 0.5f / rS;
    qpQuat->real = rS * (mpMatrix->at.x - mpMatrix->right.z);
    qpQuat->imag.z = rS * (mpMatrix->up.z + mpMatrix->at.y);
    qpQuat->imag.x = rS * (mpMatrix->up.x + mpMatrix->right.y);

    return qpQuat;
} // 0x8034EA7C

/*
 * ==================== QuatFromZDiagDomMatrix ====================
 * The matrix's trace is not positive and at.z is its largest diagonal element.
 * Name and local: Gormiti link map and DWARF (RtQuat.a rtquat.obj).
 */
static RtQuat* QuatFromZDiagDomMatrix(RtQuat* qpQuat, const RwMatrix* mpMatrix) {
    RwReal rS;

    rS = 1.0f + (mpMatrix->at.z - (mpMatrix->right.x + mpMatrix->up.y));
    rS = _rwSqrt(rS);
    qpQuat->imag.z = 0.5f * rS;
    rS = 0.5f / rS;
    qpQuat->real = rS * (mpMatrix->right.y - mpMatrix->up.x);
    qpQuat->imag.x = rS * (mpMatrix->at.x + mpMatrix->right.z);
    qpQuat->imag.y = rS * (mpMatrix->at.y + mpMatrix->up.z);

    return qpQuat;
} // 0x8034EB24

/*
 * ==================== RtQuatConvertFromMatrix ====================
 * Sets qpQuat to the rotation of an orthonormal matrix. A positive trace gives the quaternion
 * directly; otherwise the form is chosen by the largest diagonal element.
 * Locals: Gormiti DWARF (RtQuat.a rtquat.obj).
 */
RwBool RtQuatConvertFromMatrix(RtQuat* qpQuat, const RwMatrix* mpMatrix) {
    RwBool result = FALSE;

    if (qpQuat != NULL && mpMatrix != NULL) {
        result = TRUE;
    }

    if (result) {
        RwReal rTR = mpMatrix->right.x + mpMatrix->up.y + mpMatrix->at.z;

        if (rTR > 0.0f) {
            QuatFromPositiveDiagMatrix(qpQuat, mpMatrix, rTR);
        } else {
            RtQuat* (*QuatFromDiagDomMatrixFunc)(RtQuat*, const RwMatrix*);

            if (mpMatrix->right.x > mpMatrix->up.y) {
                if (mpMatrix->right.x > mpMatrix->at.z) {
                    QuatFromDiagDomMatrixFunc = QuatFromXDiagDomMatrix;
                } else {
                    QuatFromDiagDomMatrixFunc = QuatFromZDiagDomMatrix;
                }
            } else {
                if (mpMatrix->up.y > mpMatrix->at.z) {
                    QuatFromDiagDomMatrixFunc = QuatFromYDiagDomMatrix;
                } else {
                    QuatFromDiagDomMatrixFunc = QuatFromZDiagDomMatrix;
                }
            }
            QuatFromDiagDomMatrixFunc(qpQuat, mpMatrix);
        }
    }

    return result;
} // 0x8034EBCC

/*
 * ==================== RtQuatRotate ====================
 * Rotates quat by angle degrees about axis: the rotation replaces the quaternion, or is
 * multiplied in before (PRECONCAT) or after (POSTCONCAT) it.
 */
RtQuat* RtQuatRotate(RtQuat* quat, const RwV3d* axis, RwReal angle, RwOpCombineType combineOp) {
    RwReal halfAngle;
    RwReal sinHalf;

    if (quat != NULL && axis != NULL) {
        switch (combineOp) {
        case rwCOMBINEREPLACE:
            halfAngle = (RwReal)(3.14159265358979323846 / 360.0) * angle;
            sinHalf = (RwReal)sin(halfAngle);
            quat->real = (RwReal)cos(halfAngle);
            RwV3dNormalize(&quat->imag, axis);
            RwV3dScaleMacro(&quat->imag, &quat->imag, sinHalf);
            break;
        case rwCOMBINEPRECONCAT: {
            RtQuat compose;
            RtQuat source = *quat;

            halfAngle = (RwReal)(3.14159265358979323846 / 360.0) * angle;
            sinHalf = (RwReal)sin(halfAngle);
            compose.real = (RwReal)cos(halfAngle);
            RwV3dNormalize(&compose.imag, axis);
            RwV3dScaleMacro(&compose.imag, &compose.imag, sinHalf);
            RtQuatMultiply(quat, &source, &compose);
            break;
        }
        case rwCOMBINEPOSTCONCAT: {
            RtQuat compose;
            RtQuat source = *quat;

            halfAngle = (RwReal)(3.14159265358979323846 / 360.0) * angle;
            sinHalf = (RwReal)sin(halfAngle);
            compose.real = (RwReal)cos(halfAngle);
            RwV3dNormalize(&compose.imag, axis);
            RwV3dScaleMacro(&compose.imag, &compose.imag, sinHalf);
            RtQuatMultiply(quat, &compose, &source);
            break;
        }
        default:
            RWERROR((E_RW_BADPARAM, "Invalid combination type"));
            quat = NULL;
            break;
        }
    } else {
        RWERROR((E_RW_NULLP));
        quat = NULL;
    }

    return quat;
} // 0x8034ED00

/*
 * ==================== RtQuatQueryRotate ====================
 * Extracts the unit rotation axis and angle (in degrees) from a unit quaternion.
 */
const RtQuat* RtQuatQueryRotate(const RtQuat* quat, RwV3d* unitAxis, RwReal* angle) {
    if (quat != NULL && unitAxis != NULL && angle != NULL) {
        RwReal R_sin_half_theta;
        RwReal factor;
        RwReal radians;

        R_sin_half_theta = _rwSqrt(RwV3dDotProductMacro(&quat->imag, &quat->imag));
        if (R_sin_half_theta > 0.0f) {
            factor = 1.0f / R_sin_half_theta;
        } else {
            factor = 0.0f;
        }
        radians = (RwReal)atan2(R_sin_half_theta, quat->real);
        if (radians > rwPIOVER2) {
            RwReal invert = -factor;

            RwV3dScaleMacro(unitAxis, &quat->imag, invert);
            *angle = ((RwReal)360.0f / rwPI) * (rwPI - radians);
        } else {
            RwV3dScaleMacro(unitAxis, &quat->imag, factor);
            *angle = ((RwReal)360.0f / rwPI) * radians;
        }
    } else {
        RWERROR((E_RW_NULLP));
        quat = NULL;
    }

    return quat;
} // 0x8034F0E0
