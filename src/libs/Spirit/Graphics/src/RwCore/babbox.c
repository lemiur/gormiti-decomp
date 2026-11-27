// Reference: SHSM src/rwsdk/src/babbox.c
// Reference: tgsm/pbg src/rwsdk/src/babbox.c
/*
 * babbox.c: RenderWare bounding boxes. RwBBoxInitialize and RwBBoxAddPoint are inlined into
 * RwBBoxCalculate and keep copies of their own here; RwBBoxContainsPoint is reconstructed from this
 * game's target (SHSM's link has no copy of it).
 */
#include <libs/Spirit/Graphics/src/RwCore/babbox.h>

/* Sets the box to the bounds of numVerts points. */
// 0x80290F00
RwBBox* RwBBoxCalculate(RwBBox* boundBox, const RwV3d* verts, RwInt32 numVerts) {
    RwInt32 i;

    RwBBoxInitialize(boundBox, verts++);
    for (i = numVerts - 1; i != 0; i--, verts++) {
        RwBBoxAddPoint(boundBox, verts);
    }

    return boundBox;
} // 0x8032519C

/* Sets the box to the single point vertex. */
RwBBox* RwBBoxInitialize(RwBBox* boundBox, const RwV3d* vertex) {
    boundBox->inf = *vertex;
    boundBox->sup = *vertex;
    return boundBox;
} // 0x80325254

/* Adds a point to the box, growing it to contain the point. */
RwBBox* RwBBoxAddPoint(RwBBox* boundBox, const RwV3d* vertex) {
    if (boundBox->inf.x > vertex->x) {
        boundBox->inf.x = vertex->x;
    }
    if (boundBox->inf.y > vertex->y) {
        boundBox->inf.y = vertex->y;
    }
    if (boundBox->inf.z > vertex->z) {
        boundBox->inf.z = vertex->z;
    }
    if (boundBox->sup.x < vertex->x) {
        boundBox->sup.x = vertex->x;
    }
    if (boundBox->sup.y < vertex->y) {
        boundBox->sup.y = vertex->y;
    }
    if (boundBox->sup.z < vertex->z) {
        boundBox->sup.z = vertex->z;
    }

    return boundBox;
} // 0x8032527C

/* Whether vertex lies inside the box (its faces included). */
RwBool RwBBoxContainsPoint(const RwBBox* boundBox, const RwV3d* vertex) {
    if (boundBox->inf.x > vertex->x) {
        return FALSE;
    }
    if (boundBox->inf.y > vertex->y) {
        return FALSE;
    }
    if (boundBox->inf.z > vertex->z) {
        return FALSE;
    }
    if (boundBox->sup.x < vertex->x) {
        return FALSE;
    }
    if (boundBox->sup.y < vertex->y) {
        return FALSE;
    }
    if (boundBox->sup.z < vertex->z) {
        return FALSE;
    }
    return TRUE;
} // 0x803252F8
