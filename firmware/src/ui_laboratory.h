/* SPDX-License-Identifier: GPL-3.0-only */
/* Native RGB565 design tokens. No mutable state, assets or audio dependencies. */
#ifndef FELUCCA_NATIVE_LAB
#define FELUCCA_NATIVE_LAB 0
#endif
#if FELUCCA_NATIVE_LAB
/* Native small-font contrast adaptation: darker surface, brighter cream/teal. */
#define LAB_ROAST RGB(0x21,0x1c,0x18)
#define LAB_GREEN RGB(0x28,0x31,0x2a)
#define LAB_CREAM RGB(0xf4,0xea,0xd8)
#define LAB_CARAMEL RGB(0xc5,0x8d,0x50)
#define LAB_TEAL RGB(0x83,0xb6,0xa3)
#define LAB_AMBER RGB(0xe5,0xb7,0x5d)
static uint16_t ui_lab_personality(unsigned type)
{
    /* GTYPE order is CLOUD, STUTTER, FROZEN, SHIMMER, not the concept order. */
    static const uint16_t colors[4] = {RGB(0x83,0xb6,0xa3), RGB(0xde,0x9c,0x60),
                                     RGB(0x9e,0xc8,0xde), RGB(0xc3,0xa4,0xdf)};
    return colors[type & 3u];
}
#endif
