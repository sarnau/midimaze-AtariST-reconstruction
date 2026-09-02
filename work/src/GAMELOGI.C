/* GAMELOGIC.C - the player and shot movement / hit logic */

#include "OSBIND.H"
#include "TOSDEFS.H"
#include "M1.H"

/* PLAYER_DATA - 132 bytes per player/drone */

/* convert an angle into two speed components: [0] = deltaY, [1] = deltaX */

calcsnt()				/* calc_sin_table */
{
	int angle;
	int y, x;

	for (angle = 0; angle < 256; angle++) {
		y = -PLAYER_MOTION_SPEED;
		x = 0;
		rot2d(&y, &x, -angle);
		xyspeeu[angle][0] = y;
		xyspeeu[angle][1] = x;
	}
}

/*
 * 48 = PLAYER_RADIUS (radius of a player shape)
 * 65 = PLAYER_WALL_DISTANCE (minimum distance of a player to a wall)
 */
moveply(playerNo, joystickData, dronesActiveFlag)	/* move_player */
int playerNo, joystickData, dronesActiveFlag;
{
	int cellYfract, cellXfract, direction, tooCloseTop, tooCloseBottom, tooCloseLeft, tooCloseRight;
	int yOffset, xOffset, bumpOfWalls, unusedFieldY, unusedFieldX;
	int distanceY, distanceX, objectID, speedY, speedX;
	int oldDiffY, oldDiffX, surroundingWalls;
	register int playerY, playerX, player, newFieldY, newFieldX;

	player = playerNo;
	/* is a refresh pending (which will add another live to the player)? */
	if (plydaar[player].ply_refresh > 0) {
		if (--plydaar[player].ply_refresh == 0) {
			/* add another live, but limit to PLAYER_MAX_LIVES */
			if (++plydaar[player].ply_lives < 3)
				plydaar[player].ply_refresh = regenth;
			/* lives == 1 means the player was dead before */
			if (plydaar[player].ply_lives == 1) {
				if ((plydaar[player].ply_lives = revivf) == 3)
					plydaar[player].ply_refresh = 0;
				/* find a new position for the player in the maze */
				if (huntpos(player) == 0)
					return -1;	/* maze too small: fatal */
				if (player == ownnume)
					map2df = 0;	/* hide the map, start playing */
			}
			/* make a little sound that we got an additional live */
			if (player == ownnume) {
				Bconout(CON, 7);
				updhqi();
			}
		}
	}
	/* is the player dead? */
	if (plydaar[player].ply_lives == 0) {
		if (plydaar[player].ply_shoot != 0)
			movesht(player);	/* keep tracking the shot */
		if (plydaar[player].ply_reload)
			--plydaar[player].ply_reload;
		return 0;
	}
	/* deal with the rotation */
	playerY = plydaar[player].ply_y;
	playerX = plydaar[player].ply_x;
	direction = plydaar[player].ply_dir;
	unusedFieldY = (playerY >> MAZE_FIELD_SHIFT) | 1;
	unusedFieldX = (playerX >> MAZE_FIELD_SHIFT) | 1;
	if (joystickData & JOYSTICK_LEFT)
		direction -= PLAYER_MOTION_ROTATE;
	else if (joystickData & JOYSTICK_RIGHT)
		direction += 8;
	direction &= 255;
	/* fire a shot */
	if (joystickData & JOYSTICK_BUTTON) {
		if (plydaar[player].ply_reload == 0) {
			if (player == ownnume)
				Dosound(sndshoz);
			plydaar[player].ply_shootr = direction;
			plydaar[player].ply_shoot = 10;
			plydaar[player].ply_reload = reloadp;
			plydaar[player].ply_shooty = playerY;
			plydaar[player].ply_shootx = playerX;
		}
	}
	if (plydaar[player].ply_shoot != 0)
		movesht(player);
	if (plydaar[player].ply_reload)
		--plydaar[player].ply_reload;
	/* movement of the player */
	if (joystickData & JOYSTICK_UP) {
		speedY = xyspeeu[direction][0];
		speedX = xyspeeu[direction][1];
	}
	else if (joystickData & JOYSTICK_DOWN) {
		speedY = -xyspeeu[direction][0];
		speedX = -xyspeeu[direction][1];
	}
	else {
		speedY = 0;
		speedX = 0;
	}
	playerY = plydaar[player].ply_y + speedY;
	playerX = plydaar[player].ply_x + speedX;
	/* current field of the player, used to find the walls around him */
	newFieldY = (playerY >> MAZE_FIELD_SHIFT) | 1;
	newFieldX = (playerX >> MAZE_FIELD_SHIFT) | 1;
	bumpOfWalls = 1;
	/* check all objects around us */
	for (yOffset = -2; yOffset <= 2; yOffset += 2)
		for (xOffset = -2; xOffset <= 2; xOffset += 2) {
			objectID = getmazd(yOffset + newFieldY, xOffset + newFieldX, 0);
			while (objectID != -1) {
				if (objectID < 16) {	/* a player */
					if (player != objectID) {
						distanceY = plydaar[objectID].ply_y - playerY;
						if (distanceY < 0)
							distanceY = -distanceY;
						distanceX = plydaar[objectID].ply_x - playerX;
						if (distanceX < 0)
							distanceX = -distanceX;
						/* too close to another player? */
						if (distanceY < 96 && distanceX < 96) {
							/* delta before the movement was added */
							oldDiffY = plydaar[objectID].ply_y - plydaar[player].ply_y;
							if (oldDiffY < 0)
								oldDiffY = -oldDiffY;
							oldDiffX = plydaar[objectID].ply_x - plydaar[player].ply_x;
							if (oldDiffX < 0)
								oldDiffX = -oldDiffX;
							/*
							 * Allow players to touch, but not to intersect.
							 *
							 * BUG: this test is not stable.  Pushing a player
							 * out of the overlap can shove him into a
							 * neighbouring field, and if that field is a
							 * closed box he gets teleported elsewhere by the
							 * emergency check at the end of this function.  A
							 * player who did not move at all can be pushed
							 * away by one who did.
							 */
							if (oldDiffY < 96)
								speedX -= speedX < 0 ? -(96 - distanceX) : 96 - distanceX;
							else if (oldDiffX < 96)
								speedY -= speedY < 0 ? -(96 - distanceY) : 96 - distanceY;
							else if (distanceY > distanceX)
								speedY -= speedY < 0 ? -(96 - distanceY) : 96 - distanceY;
							else
								speedX -= speedX < 0 ? -(96 - distanceX) : 96 - distanceX;
							/* new position after the fix */
							playerY = plydaar[player].ply_y + speedY;
							playerX = plydaar[player].ply_x + speedX;
						}
					}
					objectID = plydaar[objectID].ply_plist;
				}
				else
					objectID = plydaar[objectID - 16].ply_slist;
			}
		}
	/* new field of the player, used to find the walls around him */
	newFieldY = (playerY >> MAZE_FIELD_SHIFT) | 1;
	newFieldX = (playerX >> MAZE_FIELD_SHIFT) | 1;
	cellYfract = playerY & 255;
	cellXfract = playerX & 255;
	/* is the player potentially too close to a wall? */
	tooCloseTop = cellYfract < 65;
	tooCloseBottom = cellYfract > 191;
	tooCloseLeft = cellXfract < 65;
	tooCloseRight = cellXfract > 191;
	if (tooCloseTop)
		yOffset = -1;
	else if (tooCloseBottom)
		yOffset = 1;
	else
		yOffset = 0;
	if (tooCloseLeft)
		xOffset = -1;
	else if (tooCloseRight)
		xOffset = 1;
	else
		xOffset = 0;
	if (bumpOfWalls) {			/* always true at this point */
		/* too close on the Y axis? */
		if (tooCloseTop || tooCloseBottom) {
			if (getmazd(yOffset + newFieldY, newFieldX, 0) == 1) {
				playerY &= -256;
				playerY += tooCloseBottom ? 191 : 65;
				bumpOfWalls = 0;
			}
		}
		/* too close on the X axis? */
		if (tooCloseLeft || tooCloseRight) {
			if (getmazd(newFieldY, xOffset + newFieldX, 0) == 1) {
				playerX &= -256;
				playerX += tooCloseRight ? 191 : 65;
				bumpOfWalls = 0;
			}
		}
	}
	/* we did not bounce off a wall, but we are in an outside corner */
	if (bumpOfWalls && yOffset != 0 && xOffset != 0) {
		if (getmazd(yOffset + newFieldY, xOffset + newFieldX, 0) == 1) {
			distanceY = tooCloseTop ? cellYfract : 256 - cellYfract;
			distanceX = tooCloseLeft ? cellXfract : 256 - cellXfract;
			/* slide along the axis which is closer; if equal along X */
			if (distanceY >= distanceX) {
				playerY &= -256;
				playerY += tooCloseBottom ? 191 : 65;
			}
			else {
				playerX &= -256;
				playerX += tooCloseRight ? 191 : 65;
			}
		}
	}
	/* drones in the game and the drone did not move, turn or have a target? */
	if (dronesActiveFlag != 0) {
		if (playerY == plydaar[player].ply_y && playerX == plydaar[player].ply_x
		    && plydaar[player].ply_dir == direction
		    && !plydaar[player].dr_rotateCounter && !plydaar[player].dr_targetLocked)
			plydaar[player].dr_isInactive = 1;	/* trigger a new motion pattern */
	}
	/* set the new position/direction of the player */
	plydaar[player].ply_y = playerY;
	plydaar[player].ply_x = playerX;
	plydaar[player].ply_dir = direction;
	/*
	 * Emergency check: did the player end up inside a closed box?  If so,
	 * hunt for a new spot in the maze.  Reaching this is itself a symptom
	 * of the collision bug above -- legitimate movement cannot put a player
	 * inside a wall.
	 */
	playerY >>= 7;
	playerY |= 1;
	playerX >>= 7;
	playerX |= 1;
	surroundingWalls = 0;
	if (getmazd(playerY - 1, playerX, 0) == 1)
		surroundingWalls++;
	if (getmazd(playerY, playerX - 1, 0) == 1)
		surroundingWalls++;
	if (getmazd(playerY + 1, playerX, 0) == 1)
		surroundingWalls++;
	if (getmazd(playerY, playerX + 1, 0) == 1)
		surroundingWalls++;
	if (surroundingWalls == 4) {
		if (huntpos(player) == 0)
			return -1;
	}
	return 0;
}

/*
 * Move the shot of a specific player, including the hit detection against
 * walls and other players.  48 = PLAYER_RADIUS.
 */
movesht(playerNo)			/* move_shoot */
int playerNo;
{
	int xOffset, yOffset, hasShot, shotDirection, zCoord, objectID;
	int distanceY, distanceX, saveShotYField, saveShotXField;
	register int player, shotY, shotX, shotYField, shotXField;

	hasShot = 1;
	player = playerNo;
	/* position and direction of the shot */
	shotY = plydaar[player].ply_shooty;
	shotX = plydaar[player].ply_shootx;
	shotDirection = plydaar[player].ply_shootr;
	/* current field of the shot, used to find the walls around it */
	shotYField = (shotY >> MAZE_FIELD_SHIFT) | 1;
	shotXField = (shotX >> MAZE_FIELD_SHIFT) | 1;
	/* the movement is calculated 3x: a shot is 3x faster than a player */
	for (zCoord = 0; zCoord < 3; zCoord++) {
		shotY += xyspeeu[shotDirection][0];
		shotX += xyspeeu[shotDirection][1];
		saveShotYField = shotYField;
		saveShotXField = shotXField;
		/* calculate the (potentially) new field */
		shotYField = (shotY >> MAZE_FIELD_SHIFT) | 1;
		shotXField = (shotX >> MAZE_FIELD_SHIFT) | 1;
		/* field changed and the field between them is a wall? */
		if ((shotYField != saveShotYField || shotXField != saveShotXField)
		    && getmazd((saveShotYField + shotYField) >> 1, (saveShotXField + shotXField) >> 1, 0) == 1) {
			plydaar[player].ply_shoot = 0;	/* the shot hit a wall */
			break;
		}
		/* check the area around the shot for targets */
		for (xOffset = -2; xOffset <= 2 && hasShot; xOffset += 2)
			for (yOffset = -2; yOffset <= 2 && hasShot; yOffset += 2) {
				objectID = getmazd(xOffset + shotYField, yOffset + shotXField, 0);
				while (objectID != -1) {
					if (objectID < 16) {	/* a player? */
						if (player != objectID && plydaar[objectID].ply_lives > 0) {
							distanceY = plydaar[objectID].ply_y - shotY;
							if (distanceY < 0)
								distanceY = -distanceY;
							distanceX = plydaar[objectID].ply_x - shotX;
							if (distanceX < 0)
								distanceX = -distanceX;
							/* within the radius: the shot hit a target! */
							if (distanceY <= 48 && distanceX <= 48) {
								if (player == ownnume)
									Dosound(sndhit);
								plydaar[objectID].ply_hitflag = 1;
								plydaar[objectID].ply_gunman = player;
								/*
								 * In team mode with friendly fire off a team
								 * member only loses a live if that does not
								 * kill him.
								 */
								if (teamflj == 0
								    || plydaar[player].ply_team != plydaar[objectID].ply_team
								    || (frndfy == 0 && plydaar[objectID].ply_lives != 1)) {
									plydaar[objectID].ply_refresh = regenth;
									if (--plydaar[objectID].ply_lives == 0) {
										plydaar[objectID].ply_refresh = reviver;
										++plydaar[player].ply_score;
										if (teamflj) {
											if (++tmscoru[plydaar[player].ply_team] == GAME_WIN_SCORE)
												nowinag = 0;	/* winner found! */
										}
										else if (plydaar[player].ply_score == GAME_WIN_SCORE)
											nowinag = 0;	/* winner found! */
									}
									plydaar[player].ply_looser = objectID;
								}
								plydaar[player].ply_shoot = 0;
								if (objectID == ownnume)
									updhqi();	/* our live status changed */
								hasShot = 0;	/* terminates all loops */
							}
						}
						objectID = plydaar[objectID].ply_plist;
					}
					else
						objectID = plydaar[objectID - 16].ply_slist;
				}
			}
	}
	plydaar[player].ply_shooty = shotY;
	plydaar[player].ply_shootx = shotX;
}
