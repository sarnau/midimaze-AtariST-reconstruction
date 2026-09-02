/* DRAWSHAPE.C - the player/drone sprite tables and the sprite rasteriser */

#include "M1.H"
#include "PLOT.H"
#include "ASM2.H"

initfsh()				/* init_faces_shapes */
{
	int spare, shapeIndex, sheight, shapeLine, sword;
	int lastBodyOffset, lastFaceOffset, lastShadowOffset;
	int shapeWidthInWords, shapeScale, shadowHeightScale, shadowHalfHeight;

	/* start with shape offset 0 for all tables */
	lastBodyOffset = lastFaceOffset = lastShadowOffset = 0;
	for (shapeIndex = 0; shapeIndex < 24; shapeIndex++) {
		/* scaling factor for the shape (32..1) with shapeIndex 0..23 */
		if ((shapeScale = 24 - shapeIndex) > 16)
			shapeScale = (shapeScale - 16) * 2 + 16;
		/* the height of the shape in lines */
		shpbhga[shapeIndex] = (shapeScale * 40 / 12 + 1) / 2;
		/* the width of the shape in 16-bit words */
		shapeWidthInWords = (shapeScale - 1) / 8 + 1;
		/* the shadow is 1/4 of the height of the object */
		if ((shpshaa[shapeIndex] = shpbhga[shapeIndex] / 4) == 0)
			shpshaa[shapeIndex] = 1;
		/* calculate the shadow image from the image of the shape itself */
		if ((shadowHeightScale = shpshaa[shapeIndex] - 1) == 0)
			shadowHeightScale = 1;
		shadowHalfHeight = shpshaa[shapeIndex] / 2;
		for (sheight = 0; shpshaa[shapeIndex] > sheight; sheight++) {
			shapeLine = (shpbhga[shapeIndex] + (sheight - shadowHalfHeight) * (shpbhga[shapeIndex] - 1) * 2 / shadowHeightScale - 1) / 2;
			for (sword = 0; sword < shapeWidthInWords; sword++)
				shadimq[sheight * shapeWidthInWords + lastShadowOffset + sword] =
					shapeLine >= 0 ? shpbaad[(long) (shapeLine * shapeWidthInWords + lastBodyOffset + sword)] : 0;
		}
		/* word offset relative to shape_ball_ptr */
		lastBodyOffset = shpboff[shapeIndex] = shpbhga[shapeIndex] * shapeWidthInWords + lastBodyOffset;
		/* word offset relative to draw_shadow_img */
		lastShadowOffset = shpsoff[shapeIndex] = shpshaa[shapeIndex] * shapeWidthInWords + lastShadowOffset;
		/* word offset relative to shape_face_ptr */
		shpfofg[shapeIndex] = shpbhga[shapeIndex] * shapeWidthInWords + lastFaceOffset;
		lastFaceOffset += shpbhga[shapeIndex] * shapeWidthInWords * 20;
	}
	if (scrreza)
		initfsb();		/* init_faces_shapes_bw */
}

initfsb()				/* init_faces_shapes_bw */
{
	int i;

	for (i = 0; i < 24; i++) {
		shpboff[i] <<= 1;
		shpfofg[i] <<= 1;
		shpsoff[i] <<= 1;
	}
	imgdblw(shadimq, 376L);		/* BODY_SHADOW_BITMAPSIZE */
	imgdblw(shpbaad, 33306L);	/* 1586 * (1 + 20) */
	shpfaw = shpbaad + 3172;	/* adjust the pointer for b/w shapes */
}

/*
 * Double the pixels of an image for b/w.  The height stays the same, it is
 * doubled in the shape drawing code with dithering.
 */
imgdblw(pp, nn)				/* image_double_width */

int *pp;
long nn;
{
	register int bitPos, bitImage;
	register long wordCount;
	register int *imgPtr;

	imgPtr = pp;
	wordCount = nn;
	while (--wordCount >= 0) {
		bitImage = 0;
		for (bitPos = 0; bitPos < 8; bitPos++)
			if ((imgPtr[wordCount] >> bitPos) & 1)
				bitImage |= 3 << (bitPos + bitPos);
		imgPtr[wordCount + wordCount + 1] = bitImage;
		bitImage = 0;
		for (bitPos = 0; bitPos < 8; bitPos++)
			if ((imgPtr[wordCount] >> (bitPos + 8)) & 1)
				bitImage |= 3 << (bitPos + bitPos);
		imgPtr[wordCount + wordCount] = bitImage;
	}
}

/*
 * draw_shape(x, size (COL 0..32 / BW 0..64), sprite (0..19),
 *            shadowOffset (COL 0..100 / BW 0..200), color)
 */
drwshap(x, size, sprite, shadowOffset, color)	/* draw_shape */
int x, size, sprite, shadowOffset, color;
{
	int shadowImageOffset, shapeIndex, y, shapeWidthInWords, height, maxHeight;
	int *imageMask;

	maxHeight = vsskyhu + vsflow;
	if (scrreza)
		size >>= 1;		/* cut the resolution in half for b/w */
	/* convert the size back into a shape index */
	if (size <= 16)
		shapeIndex = 24 - size;
	else
		shapeIndex = 8 - ((size - 15) >> 1);
	/* convert a width in pixels into a width in words */
	shapeWidthInWords = ((size - 1) >> 3) + 1;
	if (scrreza)
		shapeWidthInWords <<= 1;
	/*
	 * Draw the shadow, if it is visible.  A shadowOffset of 50 (on top of
	 * the horizon line) is invisible; a larger number moves it down.
	 */
	height = shpshaa[shapeIndex];
	if (scrreza)
		height <<= 1;
	shadowOffset += height >> 1;	/* center the shadow around the height line */
	shadowImageOffset = shpsoff[shapeIndex];
	/* clipping: the shadow is below the bottom, but its top is still visible */
	if (shadowOffset > maxHeight && shadowOffset - height + 1 <= maxHeight) {
		shadowImageOffset -= (shadowOffset - maxHeight) / (scrreza ? 2 : 1) * shapeWidthInWords;
		height -= shadowOffset - maxHeight;
		shadowOffset = maxHeight;
	}
	if (scrreza)
		height >>= 1;		/* the blit function does the doubling */
	if (shadowOffset <= maxHeight && height > 0) {
		imageMask = shadimq + (long) shadowImageOffset;
		if (scrreza)
			bldshbw(x, shadowOffset, imageMask, shapeWidthInWords, height, bwfillp[2]);
		else
			bldshcl(x, shadowOffset, imageMask, shapeWidthInWords, height, colsetc[5]);
	}
	/* draw the round shape */
	height = shpbhga[shapeIndex];
	y = (scrreza ? height : height >> 1) + vsskyhu;
	shadowImageOffset = shpboff[shapeIndex];
	imageMask = shpbaad + (long) shadowImageOffset;
	if (scrreza)
		bldshbw(x, y, imageMask, shapeWidthInWords, height, bwfillp[clcnvbm[color]]);
	else
		bldshcl(x, y, imageMask, shapeWidthInWords, height, colsetc[clcnvbm[color]]);
	/* draw the frame, the eyes and the mouth */
	shadowImageOffset = shpbhga[shapeIndex] * shapeWidthInWords * sprite;
	imageMask = shpfaw + (long) shadowImageOffset + shpfofg[shapeIndex];
	if (scrreza)
		bldshbw(x, y, imageMask, shapeWidthInWords, height, bwfillp[clcnvfq[color]]);
	else
		bldshcl(x, y, imageMask, shapeWidthInWords, height, colsetc[clcnvfq[color]]);
}
