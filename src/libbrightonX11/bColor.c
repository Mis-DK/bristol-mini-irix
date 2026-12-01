
/*
 *  Diverse Bristol audio routines.
 *  Copyright (c) by Nick Copeland <nickycopeland@hotmail.com> 1996,2012
 *
 *
 *   This program is free software; you can redistribute it and/or modify
 *   it under the terms of the GNU General Public License as published by
 *   the Free Software Foundation; either version 3 of the License, or
 *   (at your option) any later version.
 *
 *   This program is distributed in the hope that it will be useful,
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *   GNU General Public License for more details.
 *
 *   You should have received a copy of the GNU General Public License
 *   along with this program; if not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "brightonX11internals.h"

static int BNearestColor(bdisplay *, XColor *);
static int BAllocateCell(bdisplay *, XColor *);

int
BFreeColor(brightonDisplay *display, brightonPalette *color)
{
	bdisplay *bd = (bdisplay *) display->display;

	if (~display->flags & _BRIGHTON_WINDOW)
	{
		XFreeColors(bd->display, bd->cm,
			(unsigned long *) &(color->pixel), 1, 0);
	 
		if (color->gc != NULL)
			XFreeGC(bd->display, color->gc);
	}

	color->flags &= ~B_ALLOCATED;

	if (color->color) {
		brightonX11free(color->color);
		color->color = 0;
	}

	color->color = 0;
	color->gc = 0;
	/*
	 * The cell is no longer ours: mark the entry free again. Leaving the old
	 * pixel behind both made the slot unusable (findFreeColor looks for -1)
	 * and let anything still using this index draw with a cell that has since
	 * been handed to another client - that is the coloured noise on the panel.
	 */
	color->pixel = -1;

	return(0);
}


int
BAllocColorByName(brightonDisplay *display, brightonPalette *color, char *name)
{
	bdisplay *bd = (bdisplay *) display->display;
	XColor *screen, exact;

//	printf("alloc color by name %s\n", name);

	screen = (XColor *) brightonX11malloc(sizeof(XColor));

	if (~display->flags & _BRIGHTON_WINDOW)
	{
		if (XAllocNamedColor(bd->display, bd->cm, name, screen, &exact) == 0)
		{
			/*
			 * The name could not be resolved or the colormap is full. Do not
			 * hand the caller an uninitialised colour.
			 */
			screen->red = screen->green = screen->blue = 0;
			screen->pixel = BlackPixel(bd->display, bd->screen_num);
			exact = *screen;
		}
	}

	color->red = exact.red;
	color->green = exact.green;
	color->blue = exact.blue;

	color->color = screen;
	color->pixel = screen->pixel;

	color->flags |= B_ALLOCATED;

	return(0);
}

int xcolorcount;
int colormapfallbacks;
int colormapquantised;

/*
 * Allocation of graphics contexts is only required when using pixmap rendering.
 * With the XImage rendering (0.10.7 and later) the library uses just the
 * pixel values.
 */
int
BAllocGC(brightonDisplay *display, brightonPalette *color,
unsigned short r, unsigned short g, unsigned short b)
{
	bdisplay *bd = (bdisplay *) display->display;
	unsigned long valuemask = GCForeground;
	XGCValues values;
	XColor *screen = 0;

	if (color->color == 0)
	{
		screen = (XColor *) brightonX11malloc(sizeof(XColor));
		screen->red = r;
		screen->green = g;
		screen->blue = b;
		screen->flags = DoRed|DoGreen|DoBlue;

		if (~display->flags & _BRIGHTON_WINDOW)
			BAllocateCell(bd, screen);

		color->color = screen;
		color->pixel = screen->pixel;
	} else
		screen = color->color;

	values.foreground = screen->pixel;

	if (~display->flags & _BRIGHTON_WINDOW)
		color->gc = XCreateGC(bd->display,
			(Window) ((brightonWindow *) display->bwin)->win,
				valuemask, &values);

	color->flags |= B_ALLOCATED;

	xcolorcount++;

	return(0);
}

/*
 * On 8 bit PseudoColor displays the default colormap only has 256 cells and
 * the desktop and other clients use a good number of them. When XAllocColor
 * fails it leaves the pixel value undefined, so a pixmap ends up drawn in
 * whatever cells those random indices happen to hit. Look up the closest cell
 * that does exist instead, so a saturated colormap degrades to a near colour
 * instead of noise.
 */
static int
BNearestColor(bdisplay *bd, XColor *want)
{
	XColor query[256];
	Visual *visual = bd->dvi.visual;
	long bestdist = 0x7fffffff, dr, dg, db, d;
	int index, entries, best = -1;

	entries = (visual != (Visual *) 0)? visual->map_entries : 256;
	if (entries > 256)
		entries = 256;
	if (entries < 1)
		return(-1);

	for (index = 0; index < entries; index++)
		query[index].pixel = index;
	XQueryColors(bd->display, bd->cm, query, entries);

	for (index = 0; index < entries; index++)
	{
		dr = (long) query[index].red - (long) want->red;
		dg = (long) query[index].green - (long) want->green;
		db = (long) query[index].blue - (long) want->blue;
		d = (dr * dr) + (dg * dg) + (db * db);
		if (d < bestdist)
		{
			bestdist = d;
			best = index;
		}
	}

	if (best < 0)
		return(-1);

	want->red = query[best].red;
	want->green = query[best].green;
	want->blue = query[best].blue;
	want->pixel = query[best].pixel;
	want->flags = DoRed|DoGreen|DoBlue;

	return(0);
}

/*
 * Take a cell for this colour. On an 8 bit display the skins want a lot more
 * colours than the shared colormap has cells, and a plain XAllocColor failure
 * leaves the pixel undefined - that is what turned the piano keys aqua and the
 * knobs into speckle. Ask for progressively coarser versions of the colour
 * until one of them matches a cell we already own, so the greys of the knobs
 * share cells, and only fall back to the nearest existing colour if even the
 * coarsest request cannot be placed.
 */
static int brampinit = 0;

static struct {
	unsigned short r, g, b;
	unsigned long pixel;
} bramp[128];
static int brampcount = 0;

/*
 * Find the closest colour in the reserved ramp. Used as the last resort so a
 * saturated colormap degrades towards a grey or a primary instead of whatever
 * cell happens to be nearest in the shared colormap.
 */
static int
BRampColor(XColor *want)
{
	long bestdist = 0x7fffffff, dr, dg, db, d;
	int index, best = -1;

	for (index = 0; index < brampcount; index++)
	{
		dr = (long) bramp[index].r - (long) want->red;
		dg = (long) bramp[index].g - (long) want->green;
		db = (long) bramp[index].b - (long) want->blue;
		d = (dr * dr) + (dg * dg) + (db * db);

		if (d < bestdist)
		{
			bestdist = d;
			best = index;
		}
	}

	if (best < 0)
		return(-1);

	want->red = bramp[best].r;
	want->green = bramp[best].g;
	want->blue = bramp[best].b;
	want->pixel = bramp[best].pixel;
	want->flags = DoRed|DoGreen|DoBlue;

	return(0);
}

static void
BRampAdd(XColor *cell)
{
	int index;

	for (index = 0; index < brampcount; index++)
		if ((bramp[index].r == cell->red) && (bramp[index].g == cell->green)
			&& (bramp[index].b == cell->blue))
			return;

	if (brampcount >= 128)
		return;

	bramp[brampcount].r = cell->red;
	bramp[brampcount].g = cell->green;
	bramp[brampcount].b = cell->blue;
	bramp[brampcount].pixel = cell->pixel;
	brampcount++;
}

/*
 * Reserve a grey ramp and the primaries before the skins start asking for
 * cells. On an 8 bit display the panels want far more colours than the shared
 * colormap can hold, and once it is full a request for ivory white degenerates
 * to whatever cell happens to be nearest - the aqua of the desktop background.
 * With the ramp in place the skin colours quantise onto greys and primaries
 * that are close to what was asked for.
 */
static void
BAllocateRamp(bdisplay *bd)
{
	XColor cell;
	int index;

	brampinit = 1;

	/*
	 * A grey ramp for the metal of the knobs, then a coarse RGB cube so a
	 * colour that cannot be placed still lands on something with the right
	 * hue - the wood of the cabinet used to collapse onto whichever primary
	 * happened to be closest, which is why the band above the keyboard came
	 * out in reds and yellows.
	 */
	for (index = 0; index <= 16; index++)
	{
		cell.red = cell.green = cell.blue
			= (unsigned short) (index * 0xffff / 16);
		cell.flags = DoRed|DoGreen|DoBlue;
		if (XAllocColor(bd->display, bd->cm, &cell) != 0)
			BRampAdd(&cell);
	}

	for (index = 0; index < 64; index++)
	{
		cell.red = (unsigned short) ((index & 3) * 0x5555);
		cell.green = (unsigned short) (((index >> 2) & 3) * 0x5555);
		cell.blue = (unsigned short) (((index >> 4) & 3) * 0x5555);
		cell.flags = DoRed|DoGreen|DoBlue;
		if (XAllocColor(bd->display, bd->cm, &cell) != 0)
			BRampAdd(&cell);
	}
}

static int
BAllocateCell(bdisplay *bd, XColor *want)
{
	XColor cell;
	unsigned short mask;
	int shift;

	if (!brampinit)
		BAllocateRamp(bd);

	if (XAllocColor(bd->display, bd->cm, want) != 0)
		return(0);

	for (shift = 11; shift <= 15; shift++)
	{
		cell = *want;
		mask = (unsigned short) (0xffff << shift);
		cell.red &= mask;
		cell.green &= mask;
		cell.blue &= mask;
		cell.flags = DoRed|DoGreen|DoBlue;

		if (XAllocColor(bd->display, bd->cm, &cell) != 0)
		{
			*want = cell;
			colormapquantised++;
			return(0);
		}
	}

	/*
	 * Last step before falling back to the ramp: snap onto the reserved colour
	 * cube. The skins dither their wood and shading with two or three tones,
	 * and snapping them onto neighbouring cube entries keeps the gradient very
	 * nearly right instead of dropping it onto unrelated cells.
	 */
	cell.red = (unsigned short) ((((unsigned long) want->red * 4) / 0x10000)
		* 0x5555);
	cell.green = (unsigned short) ((((unsigned long) want->green * 4) / 0x10000)
		* 0x5555);
	cell.blue = (unsigned short) ((((unsigned long) want->blue * 4) / 0x10000)
		* 0x5555);
	cell.flags = DoRed|DoGreen|DoBlue;

	if (XAllocColor(bd->display, bd->cm, &cell) != 0)
	{
		*want = cell;
		colormapquantised++;
		return(0);
	}

	if (BRampColor(want) == 0)
	{
		colormapfallbacks++;
		return(0);
	}

	if (BNearestColor(bd, want) == 0)
	{
		colormapfallbacks++;
		return(0);
	}

	return(-1);
}

/*
 * This is used by the XImage interface which does not need a GC. The GC were
 * required by the XDrawPoints() interface for pixmap manipulation which is slow
 * and resource intensive.
 */
int
BAllocColor(brightonDisplay *display, brightonPalette *color,
unsigned short r, unsigned short g, unsigned short b)
{
	bdisplay *bd = (bdisplay *) display->display;

	/*
	 * Greyscale tests.
	 *	1 is average,
	 *	2 is min
	 *	3 is max
	switch ((Window) ((brightonWindow *) display->bwin)->grayscale) {
		case 1:
			r = (r + g + b) / 3;
			g = b = r;
			break;
		case 2:
			r = (r + g + b) / 6;
			g = b = r;
			break;
		case 3:
			r = (r + g + b) / 12;
			g = b = r;
			break;
		case 4:
		    if (r < g) {
   				r = r < b? r:b;
			} else {
				r = g < b? g:b;
			}
			g = b = r;
			break;
		case 5:
		    if (r > g) {
   				r = r > b? r:b;
			} else {
				r = g > b? g:b;
			}
			g = b = r;
			break;
	}
	 */

	if (color->pixel <= 0)
	{
		XColor *screen;

		screen = (XColor *) brightonX11malloc(sizeof(XColor));
		screen->red = r;
		screen->green = g;
		screen->blue = b;
		screen->flags = DoRed|DoGreen|DoBlue;

		if (~display->flags & _BRIGHTON_WINDOW)
			BAllocateCell(bd, screen);

		color->color = screen;
		color->pixel = screen->pixel;
	}

	color->flags |= B_ALLOCATED;

	xcolorcount++;

	return(0);
}

brightonPalette *
BInitColorMap(brightonDisplay *display)
{
	bdisplay *bd = (bdisplay *) display->display;

	if (display->depth == 1)
	{
		printf("cannot support monochrome monitors....\n");
		return(0);
	}

	if (display->flags & _BRIGHTON_WINDOW)
		return(display->palette);

	bd->cm = DefaultColormap(bd->display, bd->screen_num);

	if (!XMatchVisualInfo(bd->display, bd->screen_num, bd->depth,
		PseudoColor, &bd->dvi))
	{
		if (!XMatchVisualInfo(bd->display, bd->screen_num,
			bd->depth, DirectColor, &bd->dvi))
		{
			if (!XMatchVisualInfo(bd->display, bd->screen_num,
				bd->depth, TrueColor, &bd->dvi))
			{
				if (!XMatchVisualInfo(bd->display, bd->screen_num,
					bd->depth, DirectColor, &bd->dvi))
				{
					/*
					 * No Psuedos or Directs. We could consider greyscale....
					 * This is probably superfluous these days.
					 */
					printf("Prefer not to have greyscale graphics.\n");
					bd->flags |= BRIGHTON_GREYSCALE;
					return(display->palette);
				}
			} else {
				printf("Using TrueColor display\n");
			}
		} else {
			printf("Using DirectColor display\n");
		}
	} else {
		printf("Using PseudoColor display\n");
	}

/*
	printf("masks are %x %x %x\n",
		bd->dvi.red_mask, bd->dvi.red_mask, bd->dvi.red_mask);
*/

	return(display->palette);
}

