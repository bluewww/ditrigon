/* SPDX-License-Identifier: GPL-2.0-or-later */

#include "../common/hexchat.h"
#include <gtk/gtk.h>
#include "palette.h"

#define IRC_EXTENDED_MIN 16
#define IRC_DEFAULT 99

/* https://modern.ircdocs.horse/formatting.html#colors-16-98 */
static const guint32 irc_colors_16_98[] =
{
	0x470000, 0x472100, 0x474700, 0x324700, 0x004700, 0x00472c, 0x004747, 0x002747,
	0x000047, 0x2e0047, 0x470047, 0x47002a, 0x740000, 0x743a00, 0x747400, 0x517400,
	0x007400, 0x007449, 0x007474, 0x004074, 0x000074, 0x4b0074, 0x740074, 0x740045,
	0xb50000, 0xb56300, 0xb5b500, 0x7db500, 0x00b500, 0x00b571, 0x00b5b5, 0x0063b5,
	0x0000b5, 0x7500b5, 0xb500b5, 0xb5006b, 0xff0000, 0xff8c00, 0xffff00, 0xb2ff00,
	0x00ff00, 0x00ffa0, 0x00ffff, 0x008cff, 0x0000ff, 0xa500ff, 0xff00ff, 0xff0098,
	0xff5959, 0xffb459, 0xffff71, 0xcfff60, 0x6fff6f, 0x65ffc9, 0x6dffff, 0x59b4ff,
	0x5959ff, 0xc459ff, 0xff66ff, 0xff59bc, 0xff9c9c, 0xffd39c, 0xffff9c, 0xe2ff9c,
	0x9cff9c, 0x9cffdb, 0x9cffff, 0x9cd3ff, 0x9c9cff, 0xdc9cff, 0xff9cff, 0xff94d3,
	0x000000, 0x131313, 0x282828, 0x363636, 0x4d4d4d, 0x656565, 0x818181, 0x9f9f9f,
	0xbcbcbc, 0xe2e2e2, 0xffffff
};

G_STATIC_ASSERT (G_N_ELEMENTS (irc_colors_16_98) == IRC_DEFAULT - IRC_EXTENDED_MIN);

gboolean
text_color_to_rgba (int color, GdkRGBA *rgba)
{
	if (color >= IRC_EXTENDED_MIN && color < IRC_DEFAULT)
	{
		guint32 rgb = irc_colors_16_98[color - IRC_EXTENDED_MIN];

		rgba->red = ((rgb >> 16) & 0xff) / 255.0;
		rgba->green = ((rgb >> 8) & 0xff) / 255.0;
		rgba->blue = (rgb & 0xff) / 255.0;
	}
	else
	{
		if (color >= HC_STYLE_THEME_BASE)
			color -= HC_STYLE_THEME_BASE;
		if (color < 0 || color > MAX_COL)
			return FALSE;

		rgba->red = colors[color].red / 65535.0;
		rgba->green = colors[color].green / 65535.0;
		rgba->blue = colors[color].blue / 65535.0;
	}
	rgba->alpha = 1.0;
	return TRUE;
}

/* Each color is one or two decimal digits. A bare color code resets both. */
static int
parse_color (const char *text, gsize len, gsize *pos, gboolean theme, int default_color)
{
	int number;

	if (*pos >= len || !g_ascii_isdigit (text[*pos]))
		return -1;

	number = text[(*pos)++] - '0';
	if (*pos < len && g_ascii_isdigit (text[*pos]))
		number = number * 10 + text[(*pos)++] - '0';

	if (number == IRC_DEFAULT)
		return default_color;
	if (theme && number >= IRC_EXTENDED_MIN && number < COL_MARK_FG)
		return HC_STYLE_THEME_BASE + number;
	return number;
}

gsize
text_color_parse (const char *text, gsize len, gsize index, int *fg, int *bg)
{
	gboolean theme = text[index] == THEME_COLOR_CHAR;
	gsize pos = index + 1;

	*fg = parse_color (text, len, &pos, theme, HC_STYLE_COLOR_DEFAULT_FG);
	if (*fg < 0)
		*bg = -1;
	else if (pos < len && text[pos] == ',')
	{
		pos++;
		*bg = parse_color (text, len, &pos, theme, HC_STYLE_COLOR_DEFAULT_BG);
	}
	return pos;
}
