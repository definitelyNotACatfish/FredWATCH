/*******************************************************************************
 * Size: 16 px
 * Bpp: 4
 * Opts: --bpp 4 --size 16 --font C:\Users\Frederik\Desktop\localGit\FredWATCH\lvglProjects\Apps\touchPadTester\assets\Fonts\Roboto\Roboto-Bold.ttf -o C:\Users\Frederik\Desktop\localGit\FredWATCH\lvglProjects\Apps\touchPadTester\assets\Fonts\Roboto\ui_font_robotoTouchPadTester.c --format lvgl --symbols X --no-compress --no-prefilter
 ******************************************************************************/

#include "../ui.h"

#ifndef UI_FONT_ROBOTOTOUCHPADTESTER
#define UI_FONT_ROBOTOTOUCHPADTESTER 1
#endif

#if UI_FONT_ROBOTOTOUCHPADTESTER

/*-----------------
 *    BITMAPS
 *----------------*/

/*Store the image of the glyphs*/
static LV_ATTRIBUTE_LARGE_CONST const uint8_t glyph_bitmap[] = {
    /* U+0058 "X" */
    0x7f, 0xf3, 0x0, 0x1f, 0xfa, 0xd, 0xfb, 0x0,
    0x8f, 0xf1, 0x5, 0xff, 0x41, 0xff, 0x80, 0x0,
    0xcf, 0xc9, 0xfe, 0x0, 0x0, 0x3f, 0xff, 0xf6,
    0x0, 0x0, 0xa, 0xff, 0xd0, 0x0, 0x0, 0xb,
    0xff, 0xe0, 0x0, 0x0, 0x4f, 0xff, 0xf7, 0x0,
    0x0, 0xdf, 0xb8, 0xff, 0x10, 0x6, 0xff, 0x31,
    0xff, 0x90, 0xe, 0xfa, 0x0, 0x8f, 0xf2, 0x8f,
    0xf2, 0x0, 0xe, 0xfb
};


/*---------------------
 *  GLYPH DESCRIPTION
 *--------------------*/

static const lv_font_fmt_txt_glyph_dsc_t glyph_dsc[] = {
    {.bitmap_index = 0, .adv_w = 0, .box_w = 0, .box_h = 0, .ofs_x = 0, .ofs_y = 0} /* id = 0 reserved */,
    {.bitmap_index = 0, .adv_w = 163, .box_w = 10, .box_h = 12, .ofs_x = 0, .ofs_y = 0}
};

/*---------------------
 *  CHARACTER MAPPING
 *--------------------*/



/*Collect the unicode lists and glyph_id offsets*/
static const lv_font_fmt_txt_cmap_t cmaps[] =
{
    {
        .range_start = 88, .range_length = 1, .glyph_id_start = 1,
        .unicode_list = NULL, .glyph_id_ofs_list = NULL, .list_length = 0, .type = LV_FONT_FMT_TXT_CMAP_FORMAT0_TINY
    }
};



/*--------------------
 *  ALL CUSTOM DATA
 *--------------------*/

#if LV_VERSION_CHECK(8, 0, 0)
/*Store all the custom data of the font*/
static  lv_font_fmt_txt_glyph_cache_t cache;
static const lv_font_fmt_txt_dsc_t font_dsc = {
#else
static lv_font_fmt_txt_dsc_t font_dsc = {
#endif
    .glyph_bitmap = glyph_bitmap,
    .glyph_dsc = glyph_dsc,
    .cmaps = cmaps,
    .kern_dsc = NULL,
    .kern_scale = 0,
    .cmap_num = 1,
    .bpp = 4,
    .kern_classes = 0,
    .bitmap_format = 0,
#if LV_VERSION_CHECK(8, 0, 0)
    .cache = &cache
#endif
};


/*-----------------
 *  PUBLIC FONT
 *----------------*/

/*Initialize a public general font descriptor*/
#if LV_VERSION_CHECK(8, 0, 0)
const lv_font_t ui_font_robotoTouchPadTester = {
#else
lv_font_t ui_font_robotoTouchPadTester = {
#endif
    .get_glyph_dsc = lv_font_get_glyph_dsc_fmt_txt,    /*Function pointer to get glyph's data*/
    .get_glyph_bitmap = lv_font_get_bitmap_fmt_txt,    /*Function pointer to get glyph's bitmap*/
    .line_height = 12,          /*The maximum line height required by the font*/
    .base_line = 0,             /*Baseline measured from the bottom of the line*/
#if !(LVGL_VERSION_MAJOR == 6 && LVGL_VERSION_MINOR == 0)
    .subpx = LV_FONT_SUBPX_NONE,
#endif
#if LV_VERSION_CHECK(7, 4, 0) || LVGL_VERSION_MAJOR >= 8
    .underline_position = -1,
    .underline_thickness = 1,
#endif
    .dsc = &font_dsc           /*The custom font data. Will be accessed by `get_glyph_bitmap/dsc` */
};



#endif /*#if UI_FONT_ROBOTOTOUCHPADTESTER*/

