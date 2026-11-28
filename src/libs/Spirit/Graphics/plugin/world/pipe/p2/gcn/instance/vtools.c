// Unit name and boundary: Gormiti link map (RPworld.a vtools)
// Locals, parameters and statement order: Gormiti DWARF (Final and Debug builds)
/*
 * vtools.c: vertex buffer filling tool for the GameCube instanced pipeline.
 */
#include <libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/instance/geominst.h>
#include <libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/instance/vtools.h>

/* Fills the indexed vertex arrays of an instanced vertex buffer from vtxBufData according to vtxDesc. */
void _rwGCNVertexBufferFill(rwVertexDescriptor* vtxDesc, RxGameCubeVertexBuffer* vtxBufHeader,
                            rwGCNVertexBufferData* vtxBufData, int cmpNrm, RwV3d* posOrigin) {
    unsigned int count = 0;
    unsigned int i;
    unsigned int fmt;
    float scale;
    unsigned int type;

    for (i = rwGCNVA_POS; i < 21; i++) {
        switch (i) {
        case rwGCNVA_POS:
            type = (vtxDesc->VCDRegLO >> 9) & 3;
            if (type == rwGCNAT_INDEX8 || type == rwGCNAT_INDEX16) {
                unsigned int cnt = vtxDesc->VATRegA & 1;

                if (cnt == rwGCNCC_POS_XYZ) {
                    scale = (float)(1 << ((vtxDesc->VATRegA >> 4) & 0x1F));
                    fmt = (vtxDesc->VATRegA >> 1) & 7;
                    _rwGCNVtxFmtInstPos3D(vtxBufHeader->attr[count].array, (RwV3d*)vtxBufData->data[i], fmt, scale,
                                          vtxBufData->num[i], vtxBufHeader->attr[count].stride, posOrigin);
                    count++;
                }
            }
            break;

        case rwGCNVA_NRM:
            type = (vtxDesc->VCDRegLO >> 11) & 3;
            if (type == rwGCNAT_INDEX8 || type == rwGCNAT_INDEX16) {
                unsigned int cnt = (vtxDesc->VATRegA >> 9) & 1;

                fmt = (vtxDesc->VATRegA >> 10) & 7;
                if (cnt == rwGCNCC_NRM_NBT) {
                    if (!cmpNrm) {
                        _rwGCNVtxFmtInstNBT(vtxBufHeader->attr[count].array, (RwV3d*)vtxBufData->data[i], fmt,
                                            vtxBufData->num[i], vtxBufHeader->attr[count].stride);
                    } else {
                        _rwGCNVtxFmtInstNBTCmp(vtxBufHeader->attr[count].array, (RwV3d*)vtxBufData->data[i], fmt,
                                               vtxBufData->num[i], vtxBufHeader->attr[count].stride);
                    }
                } else {
                    if (!cmpNrm) {
                        _rwGCNVtxFmtInstNrm(vtxBufHeader->attr[count].array, (RwV3d*)vtxBufData->data[i], fmt,
                                            vtxBufData->num[i], vtxBufHeader->attr[count].stride);
                    } else {
                        _rwGCNVtxFmtInstNrmCmp(vtxBufHeader->attr[count].array, (RwV3d*)vtxBufData->data[i], fmt,
                                               vtxBufData->num[i], vtxBufHeader->attr[count].stride);
                    }
                }
                count++;
            }
            break;

        case rwGCNVA_CLR0:
        case rwGCNVA_CLR1:
            type = (vtxDesc->VCDRegLO >> (13 + (i - rwGCNVA_CLR0) * 2)) & 3;
            if (type == rwGCNAT_INDEX8 || type == rwGCNAT_INDEX16) {
                fmt = (vtxDesc->VATRegA >> (14 + (i - rwGCNVA_CLR0) * 4)) & 7;
                _rwGCNVtxFmtInstClr(vtxBufHeader->attr[count].array, (RwRGBA*)vtxBufData->data[i], fmt,
                                    vtxBufData->num[i], vtxBufHeader->attr[count].stride);
                count++;
            }
            break;

        case rwGCNVA_TEX0:
            type = vtxDesc->VCDRegHI & 3;
            if (type == rwGCNAT_INDEX8 || type == rwGCNAT_INDEX16) {
                scale = (float)(1 << ((vtxDesc->VATRegA >> 25) & 0x1F));
                fmt = (vtxDesc->VATRegA >> 22) & 7;
                _rwGCNVtxFmtInstTex(vtxBufHeader->attr[count].array, (RwTexCoords*)vtxBufData->data[i], fmt, scale,
                                    vtxBufData->num[i], vtxBufHeader->attr[count].stride);
                count++;
            }
            break;

        case rwGCNVA_TEX1:
            type = (vtxDesc->VCDRegHI >> 2) & 3;
            if (type == rwGCNAT_INDEX8 || type == rwGCNAT_INDEX16) {
                /* Original omits parens around the shift, masking after the shift. */
                scale = (float)(1 << (vtxDesc->VATRegB >> 4) & 0x1F);
                fmt = (vtxDesc->VATRegB >> 1) & 7;
                _rwGCNVtxFmtInstTex(vtxBufHeader->attr[count].array, (RwTexCoords*)vtxBufData->data[i], fmt, scale,
                                    vtxBufData->num[i], vtxBufHeader->attr[count].stride);
                count++;
            }
            break;

        case rwGCNVA_TEX2:
            type = (vtxDesc->VCDRegHI >> 4) & 3;
            if (type == rwGCNAT_INDEX8 || type == rwGCNAT_INDEX16) {
                scale = (float)(1 << (vtxDesc->VATRegB >> 13) & 0x1F);
                fmt = (vtxDesc->VATRegB >> 10) & 7;
                _rwGCNVtxFmtInstTex(vtxBufHeader->attr[count].array, (RwTexCoords*)vtxBufData->data[i], fmt, scale,
                                    vtxBufData->num[i], vtxBufHeader->attr[count].stride);
                count++;
            }
            break;

        case rwGCNVA_TEX3:
            type = (vtxDesc->VCDRegHI >> 6) & 3;
            if (type == rwGCNAT_INDEX8 || type == rwGCNAT_INDEX16) {
                scale = (float)(1 << (vtxDesc->VATRegB >> 22) & 0x1F);
                fmt = (vtxDesc->VATRegB >> 19) & 7;
                _rwGCNVtxFmtInstTex(vtxBufHeader->attr[count].array, (RwTexCoords*)vtxBufData->data[i], fmt, scale,
                                    vtxBufData->num[i], vtxBufHeader->attr[count].stride);
                count++;
            }
            break;

        case rwGCNVA_TEX4:
            type = (vtxDesc->VCDRegHI >> 8) & 3;
            if (type == rwGCNAT_INDEX8 || type == rwGCNAT_INDEX16) {
                scale = (float)(1 << (vtxDesc->VATRegC & 0x1F));
                fmt = (vtxDesc->VATRegB >> 28) & 7;
                _rwGCNVtxFmtInstTex(vtxBufHeader->attr[count].array, (RwTexCoords*)vtxBufData->data[i], fmt, scale,
                                    vtxBufData->num[i], vtxBufHeader->attr[count].stride);
                count++;
            }
            break;

        case rwGCNVA_TEX5:
            type = (vtxDesc->VCDRegHI >> 10) & 3;
            if (type == rwGCNAT_INDEX8 || type == rwGCNAT_INDEX16) {
                scale = (float)(1 << ((vtxDesc->VATRegC >> 9) & 0x1F));
                fmt = (vtxDesc->VATRegC >> 6) & 7;
                _rwGCNVtxFmtInstTex(vtxBufHeader->attr[count].array, (RwTexCoords*)vtxBufData->data[i], fmt, scale,
                                    vtxBufData->num[i], vtxBufHeader->attr[count].stride);
                count++;
            }
            break;

        case rwGCNVA_TEX6:
            type = (vtxDesc->VCDRegHI >> 12) & 3;
            if (type == rwGCNAT_INDEX8 || type == rwGCNAT_INDEX16) {
                scale = (float)(1 << ((vtxDesc->VATRegC >> 18) & 0x1F));
                fmt = (vtxDesc->VATRegC >> 15) & 7;
                _rwGCNVtxFmtInstTex(vtxBufHeader->attr[count].array, (RwTexCoords*)vtxBufData->data[i], fmt, scale,
                                    vtxBufData->num[i], vtxBufHeader->attr[count].stride);
                count++;
            }
            break;

        case rwGCNVA_TEX7:
            type = (vtxDesc->VCDRegHI >> 14) & 3;
            if (type == rwGCNAT_INDEX8 || type == rwGCNAT_INDEX16) {
                scale = (float)(1 << ((vtxDesc->VATRegC >> 27) & 0x1F));
                fmt = (vtxDesc->VATRegC >> 24) & 7;
                _rwGCNVtxFmtInstTex(vtxBufHeader->attr[count].array, (RwTexCoords*)vtxBufData->data[i], fmt, scale,
                                    vtxBufData->num[i], vtxBufHeader->attr[count].stride);
                count++;
            }
            break;
        }
    }
} // 0x80322EE4
