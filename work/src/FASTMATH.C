

/* ---- F197CA.C ---- */
#include "M1.H"

/* FASTMATH.C - fast_sin() */

/*
 * Calculate the sin() of an angle (0..255) in the value range 0..256,
 * multiplied by factor.  sine_table[] only holds 65 entries of the first
 * quarter of the sine wave; the rest is mirrored or flipped.
 */
fastsin(factor, angle)			/* fast_sin */

int factor, angle;
{
	angle &= 255;
	if (angle >= 128) {
		angle -= 128;
		factor = -factor;
	}
	if (angle >= 64)
		angle = 128 - angle;
	return(mulsdiv(factor, sintabl[(long) angle], 256));
}

/* ---- F1982E.C ---- */
/* FASTMATH.C - fast_cos() */

/*
 * Calculate the cos() of an angle (0..255) in the value range 0..256,
 * multiplied by factor.
 */
fastcos(factor, angle)			/* fast_cos */
int factor, angle;
{
	return(fastsin(factor, 64 - angle));
}

/* ---- F19850.C ---- */
/* FASTMATH.C - rotate2d() */

/*
 * A 2D rotation of X/Y around an angle (0..255).  The standard formula
 * applies (f = angle):
 *	x' = x cos f - y sin f
 *	y' = y cos f + x sin f
 */
rot2d(px, py, angle)			/* rotate2d */
int *px, *py, angle;
{
	int retX;

	retX = fastcos(*px, angle) - fastsin(*py, angle);
	*py = fastsin(*px, angle) + fastcos(*py, angle);
	*px = retX;
}
