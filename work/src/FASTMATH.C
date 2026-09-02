/*
 * FASTMATH.C -- game text 0x197ca..0x198ba
 *
 * The game's trigonometry.  Everything is fixed-point in "direction units":
 * a full turn is 256, not 360, so an angle masks cleanly with & 255 and the
 * quarter-wave table needs only 65 entries.  Results are scaled by 256.
 *
 * sintabl[] itself lives in M1.C; GAMELOGI.C's calcsnt() fills it.
 */

#include "M1.H"

/* ============ F197CA (game text 0x197ca) ============ */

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

/* ============ F1982E (game text 0x1982e) ============ */

/*
 * Calculate the cos() of an angle (0..255) in the value range 0..256,
 * multiplied by factor.
 */
fastcos(factor, angle)			/* fast_cos */
int factor, angle;
{
	return(fastsin(factor, 64 - angle));
}

/* ============ F19850 (game text 0x19850) ============ */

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
