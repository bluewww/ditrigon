/* SPDX-License-Identifier: GPL-2.0-or-later */

#include "../src/common/hexchat.h"
#include <gtk/gtk.h>
#include "../src/fe-gtk4/palette.h"

HcColor16 colors[MAX_COL + 1];

static guint32
rgb (int index)
{
	GdkRGBA rgba;

	g_assert_true (text_color_to_rgba (index, &rgba));
	g_assert_cmpfloat (rgba.alpha, ==, 1.0);
	return ((guint32) (rgba.red * 255 + 0.5) << 16) |
			 ((guint32) (rgba.green * 255 + 0.5) << 8) |
			 (guint32) (rgba.blue * 255 + 0.5);
}

static void
test_extended_colors (void)
{
	/* Reference rows from https://modern.ircdocs.horse/formatting.html#colors-16-98 */
	const char *reference =
		"470000 472100 474700 324700 004700 00472c 004747 002747 000047 2e0047 470047 47002a "
		"740000 743a00 747400 517400 007400 007449 007474 004074 000074 4b0074 740074 740045 "
		"b50000 b56300 b5b500 7db500 00b500 00b571 00b5b5 0063b5 0000b5 7500b5 b500b5 b5006b "
		"ff0000 ff8c00 ffff00 b2ff00 00ff00 00ffa0 00ffff 008cff 0000ff a500ff ff00ff ff0098 "
		"ff5959 ffb459 ffff71 cfff60 6fff6f 65ffc9 6dffff 59b4ff 5959ff c459ff ff66ff ff59bc "
		"ff9c9c ffd39c ffff9c e2ff9c 9cff9c 9cffdb 9cffff 9cd3ff 9c9cff dc9cff ff9cff ff94d3 "
		"000000 131313 282828 363636 4d4d4d 656565 818181 9f9f9f bcbcbc e2e2e2 ffffff";
	int i;

	for (i = 16; i <= 98; i++)
	{
		char text[8];
		int fg, bg;
		guint32 expected = g_ascii_strtoull (reference + (i - 16) * 7, NULL, 16);

		g_snprintf (text, sizeof text, "\003%02d,%02d", i, i);
		g_assert_cmpuint (text_color_parse (text, strlen (text), 0, &fg, &bg), ==, 6);
		g_assert_cmphex (rgb (fg), ==, expected);
		g_assert_cmphex (rgb (bg), ==, expected);
	}
}

static void
test_theme_colors (void)
{
	int fg, bg;
	char local[] = "\00516,31";

	colors[15] = (HcColor16) { 0x1111, 0x2222, 0x3333 };
	colors[16] = (HcColor16) { 0x4444, 0x5555, 0x6666 };
	colors[31] = (HcColor16) { 0x7777, 0x8888, 0x9999 };
	colors[COL_FG] = (HcColor16) { 0xaaaa, 0xbbbb, 0xcccc };
	colors[COL_BG] = (HcColor16) { 0xdddd, 0xeeee, 0xffff };

	text_color_parse (local, strlen (local), 0, &fg, &bg);
	g_assert_cmphex (rgb (fg), ==, 0x445566);
	g_assert_cmphex (rgb (bg), ==, 0x778899);

	text_color_parse ("\00316,31", 6, 0, &fg, &bg);
	g_assert_cmphex (rgb (fg), ==, 0x470000);
	g_assert_cmphex (rgb (bg), ==, 0x517400);

	text_color_parse ("\00315", 3, 0, &fg, &bg);
	g_assert_cmphex (rgb (fg), ==, 0x112233);
	g_assert_cmphex (rgb (bg), ==, 0x517400);

	text_color_parse ("\00399,99", 6, 0, &fg, &bg);
	g_assert_cmphex (rgb (fg), ==, 0xaabbcc);
	g_assert_cmphex (rgb (bg), ==, 0xddeeff);

	text_color_parse ("\003", 1, 0, &fg, &bg);
	g_assert_cmpint (fg, ==, -1);
	g_assert_cmpint (bg, ==, -1);
}

int
main (int argc, char **argv)
{
	g_test_init (&argc, &argv, NULL);
	g_test_add_func ("/colors/extended", test_extended_colors);
	g_test_add_func ("/colors/theme", test_theme_colors);
	return g_test_run ();
}
