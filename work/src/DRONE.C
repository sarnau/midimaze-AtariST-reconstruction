/*
 * drone.c -- the drone (computer player) AI (text 0x40f8 .. 0x146d4)
 *
 * Assembled from the 25 per-function files F40F8 F4C42 F57FA F5D4E F5E5E
 * F6400 F77C4 F7B36 F7CEE F7E06 F7F80 F80FE F827C F83F6 F8734 F8BE0 FE350
 * FFC36 F1128E F12B6A F14476 F144E2 F14564 F145E6 F14652, in text order.
 *
 * The module ends at 0x146d4 (redraw_window_background), which is the first
 * function of aesinit.c.  drone.c has NO initialised globals and no string
 * literals -- hence the gap in the game's data segment over this whole range
 * (see ASSEMBLY.md).
 *
 * NOTE calc_drone_angle_table (text 0x3bc) is NOT here: it lives in the very
 * first module (rungame.c area); the ANSI reference's author moved it into
 * his drone.c.
 */



#include "M1.H"

#define MAZE_MAX_SIZE		64	/* 64x64 fields is the maximum maze size */
#define MAZE_FIELD_SHIFT	7	/* pixel -> maze field shift */
#define MAZE_FIELD_EMPTY	-1	/* empty field; also ends ply_plist/ply_slist */

#define YES	1
#define NO	0

/*
 * The 132-byte player/drone record.  Offsets and total size are load-bearing;
 * the field NAMES are the ones from the ANSI reconstruction.
 */

/* set by drone_check_directions(): is that neighbour field free? */
/* set by drone_sub_findMoveToTarget(): which way does the drone want to go? */

/* ============ F40F8 (game text 0x40f8) ============ */
/*
 * drone_setup(humanPlayers)
 */
drsetup(humanPlayers)
int humanPlayers;
{
	int unused_1, unused_2;		/* spare frame slots */
	int humanSoloPlayerList[18];
	int currentHumanSoloPlayer;
	int allPlayerCount;
	int team0Index;
	int playerIndex;
	int team0HasMembers;
	int team1HasMembers;
	int team2HasMembers;
	int team3HasMembers;
	int team0[18];
	int team1[18];
	int team2[18];
	int team3[18];
	int team1Index;
	int team2Index;
	int team3Index;
	int teamCount;
	int team0Attackable;
	int team1Attackable;
	int team2Attackable;
	int team3Attackable;

	/* reset all iterator variables */
	currentHumanSoloPlayer = 0;
	allPlayerCount = 0;
	team0Index = 0;			/* set twice to 0... */
	team0HasMembers = team1HasMembers = team2HasMembers = team3HasMembers = 0;
	team0Index = team1Index = team2Index = team3Index = 0;
	teamCount = 0;
	team0Attackable = team1Attackable = team2Attackable = team3Attackable = 0;
	/* all drones and all human players */
	allPlayerCount = drontv[0] + drontv[1] + drontv[2] + humanPlayers;
	if (teamflj) {
		/* Team mode: build lists of all team members including drones */
		for (playerIndex = 0; playerIndex < allPlayerCount; playerIndex++) {
			switch (plydaar[playerIndex].ply_team) {
			case 0:
				team0[team0Index++] = playerIndex;
				break;
			case 1:
				team1[team1Index++] = playerIndex;
				break;
			case 2:
				team2[team2Index++] = playerIndex;
				break;
			case 3:
				team3[team3Index++] = playerIndex;
				break;
			}
		}
		/* terminate the lists */
		team0[team0Index] = -1;
		team1[team1Index] = -1;
		team2[team2Index] = -1;
		team3[team3Index] = -1;
		/* Check all teams for members; a team without members is ignored.
		 * To start with, every team that has members is attackable. */
		if (team0[0] != -1) {
			teamCount++;
			team0HasMembers = team0Attackable = 1;
		}
		if (team1[0] != -1) {
			teamCount++;
			team1HasMembers = team1Attackable = 1;
		}
		if (team2[0] != -1) {
			teamCount++;
			team2HasMembers = team2Attackable = 1;
		}
		if (team3[0] != -1) {
			teamCount++;
			team3HasMembers = team3Attackable = 1;
		}
		if (teamCount == 1) {
			/* only one team: nobody has a target, this is just moving around */
			for (playerIndex = 0; playerIndex < allPlayerCount; playerIndex++)
				plydaar[playerIndex].dr_currentTarget = -1;
		} else {
			/* Iterate over all player teams and pick an individual player
			 * from a different team as a target.  The distribution is
			 * neither fair nor random, and it is surprising that not the
			 * whole team is a target but always one specific player. */
			team0Index = team1Index = team2Index = team3Index = 0;
			for (playerIndex = 0; playerIndex < allPlayerCount; playerIndex++) {
				switch (plydaar[playerIndex].ply_team) {
				case 0:	/* Team #0 (#1..#3 are quasi-identical) */
					/* only standard or ninja drones have targets anyway */
					if (plydaar[playerIndex].dr_type == DRONE_NINJA || plydaar[playerIndex].dr_type == DRONE_STANDARD) {
						if (team1HasMembers && team1Attackable) {
							/* iterate through the list; at the end restart at the beginning */
							if (team1[team1Index] == -1)
								team1Index = 0;
							/* pick a player as a target */
							plydaar[playerIndex].dr_currentTarget = team1[team1Index];
							team1Index++;
							/* if a different team has members, switch to it next
							 * round by making this one non-attackable */
							if (team2HasMembers || team3HasMembers)
								team1Attackable = 0;
							if (team2HasMembers)
								team2Attackable = 1;
							if (team3HasMembers)
								team3Attackable = 1;
						} else if (team2HasMembers && team2Attackable) {
							if (team2[team2Index] == -1)
								team2Index = 0;
							plydaar[playerIndex].dr_currentTarget = team2[team2Index];
							team2Index++;
							if (team1HasMembers || team3HasMembers)
								team2Attackable = 0;
							if (team3HasMembers)
								team3Attackable = 1;
							else if (team1HasMembers)
								team1Attackable = 1;
						} else if (team3HasMembers && team3Attackable) {
							if (team3[team3Index] == -1)
								team3Index = 0;
							plydaar[playerIndex].dr_currentTarget = team3[team3Index];
							team3Index++;
							if (team1HasMembers || team2HasMembers)
								team3Attackable = 0;
							if (team1HasMembers)
								team1Attackable = 1;
							if (team2HasMembers)
								team2Attackable = 1;
						}
						plydaar[playerIndex].dr_permanentTarget = plydaar[playerIndex].dr_currentTarget;
					}
					break;
				case 1:	/* Team #1 */
					if (plydaar[playerIndex].dr_type == DRONE_NINJA || plydaar[playerIndex].dr_type == DRONE_STANDARD) {
						if (team0HasMembers && team0Attackable) {
							if (team0[team0Index] == -1)
								team0Index = 0;
							plydaar[playerIndex].dr_currentTarget = team0[team0Index];
							team0Index++;
							if (team3HasMembers || team2HasMembers)
								team0Attackable = 0;
							if (team3HasMembers)
								team3Attackable = 1;
							if (team2HasMembers)
								team2Attackable = 1;
						} else if (team2HasMembers && team2Attackable) {
							if (team2[team2Index] == -1)
								team2Index = 0;
							plydaar[playerIndex].dr_currentTarget = team2[team2Index];
							team2Index++;
							if (team0HasMembers || team3HasMembers)
								team2Attackable = 0;
							if (team3HasMembers)
								team3Attackable = 1;
							else if (team0HasMembers)
								team0Attackable = 1;
						} else if (team3HasMembers && team3Attackable) {
							if (team3[team3Index] == -1)
								team3Index = 0;
							plydaar[playerIndex].dr_currentTarget = team3[team3Index];
							team3Index++;
							if (team0HasMembers || team2HasMembers)
								team3Attackable = 0;
							if (team0HasMembers)
								team0Attackable = 1;
							if (team2HasMembers)
								team2Attackable = 1;
						}
						plydaar[playerIndex].dr_permanentTarget = plydaar[playerIndex].dr_currentTarget;
					}
					break;
				case 2:	/* Team #2 */
					if (plydaar[playerIndex].dr_type == DRONE_NINJA || plydaar[playerIndex].dr_type == DRONE_STANDARD) {
						if (team1HasMembers && team1Attackable) {
							if (team1[team1Index] == -1)
								team1Index = 0;
							plydaar[playerIndex].dr_currentTarget = team1[team1Index];
							team1Index++;
							if (team0HasMembers || team3HasMembers)
								team1Attackable = 0;
							if (team0HasMembers)
								team0Attackable = 1;
							if (team3HasMembers)
								team3Attackable = 1;
						} else if (team0HasMembers && team0Attackable) {
							if (team0[team0Index] == -1)
								team0Index = 0;
							plydaar[playerIndex].dr_currentTarget = team0[team0Index];
							team0Index++;
							if (team1HasMembers || team3HasMembers)
								team0Attackable = 0;
							if (team3HasMembers)
								team3Attackable = 1;
							else if (team1HasMembers)
								team1Attackable = 1;
						} else if (team3HasMembers && team3Attackable) {
							if (team3[team3Index] == -1)
								team3Index = 0;
							plydaar[playerIndex].dr_currentTarget = team3[team3Index];
							team3Index++;
							if (team0HasMembers || team1HasMembers)
								team3Attackable = 0;
							if (team0HasMembers)
								team0Attackable = 1;
							if (team1HasMembers)
								team1Attackable = 1;
						}
						plydaar[playerIndex].dr_permanentTarget = plydaar[playerIndex].dr_currentTarget;
					}
					break;
				case 3:	/* Team #3 */
					if (plydaar[playerIndex].dr_type == DRONE_NINJA || plydaar[playerIndex].dr_type == DRONE_STANDARD) {
						if (team1HasMembers && team1Attackable) {
							if (team1[team1Index] == -1)
								team1Index = 0;
							plydaar[playerIndex].dr_currentTarget = team1[team1Index];
							team1Index++;
							if (team2HasMembers || team0HasMembers)
								team1Attackable = 0;
							if (team2HasMembers)
								team2Attackable = 1;
							if (team0HasMembers)
								team0Attackable = 1;
						} else if (team2HasMembers && team2Attackable) {
							if (team2[team2Index] == -1)
								team2Index = 0;
							plydaar[playerIndex].dr_currentTarget = team2[team2Index];
							team2Index++;
							if (team0HasMembers || team1HasMembers)
								team2Attackable = 0;
							if (team0HasMembers)
								team0Attackable = 1;
							else if (team1HasMembers)
								team1Attackable = 1;
						} else if (team0HasMembers && team0Attackable) {
							if (team0[team0Index] == -1)
								team0Index = 0;
							plydaar[playerIndex].dr_currentTarget = team0[team0Index];
							team0Index++;
							if (team1HasMembers || team2HasMembers)
								team0Attackable = 0;
							if (team1HasMembers)
								team1Attackable = 1;
							if (team2HasMembers)
								team2Attackable = 1;
						}
						plydaar[playerIndex].dr_permanentTarget = plydaar[playerIndex].dr_currentTarget;
					}
					break;
				}
			}
		}
	} else {
		/* Individual mode with no teams.  Here drones _only_ attack humans,
		 * never other drones! */

		/* create a -1 terminated list of all human players */
		for (playerIndex = 0; playerIndex < humanPlayers; playerIndex++)
			humanSoloPlayerList[playerIndex] = playerIndex;
		humanSoloPlayerList[playerIndex] = -1;
		/* go through all drone players */
		for (playerIndex = humanPlayers; playerIndex < allPlayerCount; playerIndex++) {
			/* only standard and ninja drones actually have targets */
			if (plydaar[playerIndex].dr_type == DRONE_NINJA || plydaar[playerIndex].dr_type == DRONE_STANDARD)
				/* add all players as potential human enemies */
				for (team0Index = 0; humanSoloPlayerList[team0Index] != -1; team0Index++)
					plydaar[playerIndex].dr_humanEnemies[(long) team0Index] = humanSoloPlayerList[team0Index];
			/*
			 * LATENT BUG: this sits OUTSIDE the `if` above, so for a
			 * DRONE_TARGET -- which never gets a list -- the
			 * terminator lands at whatever index the previous
			 * drone's fill loop left in team0Index.  Harmless: those
			 * drones never fire.  See BUGS.md #9.
			 */
			/* set the end of the enemy list */
			plydaar[playerIndex].dr_humanEnemies[(long) team0Index] = -1;
			/* Share the players out as targets to all drones by picking one and
			 * then moving on to the next player as the next target. */
			if (humanSoloPlayerList[currentHumanSoloPlayer] == -1) {
				/* end of the list reached, start again at the beginning */
				plydaar[playerIndex].dr_currentTarget = plydaar[playerIndex].dr_humanEnemies[(long) (currentHumanSoloPlayer = 0)];
				plydaar[playerIndex].dr_permanentTarget = plydaar[playerIndex].dr_currentTarget;
			} else {
				/* pick a human enemy as current and permanent target */
				plydaar[playerIndex].dr_currentTarget = plydaar[playerIndex].dr_humanEnemies[(long) currentHumanSoloPlayer++];
				plydaar[playerIndex].dr_permanentTarget = plydaar[playerIndex].dr_currentTarget;
			}
		}
	}
}

/* ============ F4C42 (game text 0x4c42) ============ */
/*
 * drone_action(player)
 */
dracton(player)
int player;
{
	int i;
	int target_player;

	switch (plydaar[player].dr_type) {
	case DRONE_NINJA:
		/* the player is dead, reset all temporary variables */
		if (plydaar[player].ply_lives <= 0) {
			plydaar[player].dr_dir[0] = 0;
			plydaar[player].dr_targetLocked = 0;
			plydaar[player].dr_fieldIndex = 0;
			plydaar[player].dr_field[0].y = 0;
			plydaar[player].dr_upRotationCounter = 0;
			plydaar[player].dr_rotateCounter = 0;
			break;
		}
		/* Did the drone get hit by a human?  It will not attack another
		 * drone, even in a different team! */
		if (plydaar[player].ply_hitflag
		    && plydaar[player].ply_gunman != plydaar[player].dr_currentTarget
		    && plydaar[plydaar[player].ply_gunman].dr_type != DRONE_NINJA
		    && plydaar[plydaar[player].ply_gunman].dr_type != DRONE_STANDARD) {
			if (plydaar[plydaar[player].ply_gunman].ply_team != plydaar[player].ply_team && teamflj) {
				/* player in a different team => attack */
				plydaar[player].dr_currentTarget = plydaar[player].ply_gunman;
				plydaar[player].dr_dir[0] = 0;
				plydaar[player].dr_targetLocked = 0;
				plydaar[player].dr_fieldIndex = 0;
				plydaar[player].dr_field[0].y = 0;
				plydaar[player].dr_upRotationCounter = 0;
				plydaar[player].dr_rotateCounter = 0;
			} else if (!teamflj) {
				/* no teams active => attack */
				plydaar[player].dr_currentTarget = plydaar[player].ply_gunman;
				plydaar[player].dr_dir[0] = 0;
				plydaar[player].dr_targetLocked = 0;
				plydaar[player].dr_fieldIndex = 0;
				plydaar[player].dr_field[0].y = 0;
				plydaar[player].dr_upRotationCounter = 0;
				plydaar[player].dr_rotateCounter = 0;
			}
			/* only other case: same team as the player => ignore the hit */
		}
		/* no target in team mode?  Then just move around */
		target_player = plydaar[player].dr_currentTarget;
		if (target_player < 0 && teamflj) {
			drchkdr(player, &drcanaa, &drcanaj, &drcai, &drcanan, 0, 0, 0);
			drgenjs(player);
			break;
		} else {
			if (plydaar[target_player].ply_lives <= 0 && !teamflj) {
				/* target exists and is dead in single-player mode */
				plydaar[player].dr_dir[0] = 0;
				plydaar[player].dr_fieldIndex = 0;
				plydaar[player].dr_field[0].y = 0;
				plydaar[player].dr_upRotationCounter = 0;
				plydaar[player].dr_rotateCounter = 0;
				if (plydaar[player].dr_targetLocked)
					drfindm(player);
				if (plydaar[plydaar[player].dr_permanentTarget].ply_lives > 0) {
					/* the permanent target is alive => new current target */
					plydaar[player].dr_currentTarget = plydaar[player].dr_permanentTarget;
					target_player = plydaar[player].dr_currentTarget;
				} else {
					/* look for a new current target */
					/*
					 * LATENT BUG: the test indexes plydaar[] by
					 * POSITION in the list while the assignment
					 * below takes the list's VALUE.  Equivalent
					 * only because the solo setup fills the list
					 * as [j] = j.  See BUGS.md #8.
					 */
					for (i = 0; plydaar[player].dr_humanEnemies[(long) i] != -1; i++) {
						if (plydaar[i].ply_lives > 0
						    && plydaar[i].dr_type != DRONE_NINJA
						    && plydaar[i].dr_type != DRONE_STANDARD) {
							plydaar[player].dr_currentTarget = plydaar[player].dr_humanEnemies[(long) i];
							target_player = plydaar[player].dr_currentTarget;
							break;
						}
					}
				}
			} else if (plydaar[target_player].ply_lives <= 0 && teamflj) {
				/* target exists and is dead in team mode */
				plydaar[player].dr_dir[0] = 0;
				plydaar[player].dr_fieldIndex = 0;
				plydaar[player].dr_field[0].y = 0;
				plydaar[player].dr_targetLocked = 0;
				plydaar[player].dr_fireDirection = -1;
				plydaar[player].dr_upRotationCounter = 0;
				plydaar[player].dr_rotateCounter = 0;
				/* just move around */
				drchkdr(player, &drcanaa, &drcanaj, &drcai, &drcanan, 0, 0, 0);
				drgenjs(player);
				break;
			}
		}
		if (plydaar[target_player].ply_lives <= 0) {
			/* target is dead => reset everything and just move around */
			plydaar[player].dr_dir[0] = 0;
			plydaar[player].dr_fieldIndex = 0;
			plydaar[player].dr_field[0].y = 0;
			plydaar[player].dr_targetLocked = 0;
			plydaar[player].dr_upRotationCounter = 0;
			plydaar[player].dr_rotateCounter = 0;
			drchkdr(player, &drcanaa, &drcanaj, &drcai, &drcanan, 0, 0, 0);
			drgenjs(player);
			break;
		}
		if (drmove(player))
			break;
		drninja(player);
		drgenjs(player);
		break;
	case DRONE_TARGET:
		/* the player is dead, reset all temporary variables */
		if (plydaar[player].ply_lives <= 0) {
			plydaar[player].dr_dir[0] = 0;
			plydaar[player].dr_targetLocked = 0;
			plydaar[player].dr_upRotationCounter = 0;
			plydaar[player].dr_rotateCounter = 0;
		}
		if (drmove(player))
			break;
		/* just move around */
		drchkdr(player, &drcanaa, &drcanaj, &drcai, &drcanan, 0, 0, 0);
		drgenjs(player);
		break;
	case DRONE_STANDARD:
		/* the player is dead, reset all temporary variables */
		if (plydaar[player].ply_lives <= 0) {
			plydaar[player].dr_dir[0] = 0;
			plydaar[player].dr_targetLocked = 0;
			plydaar[player].dr_fieldIndex = 0;
			plydaar[player].dr_field[0].y = 0;
			plydaar[player].dr_upRotationCounter = 0;
			plydaar[player].dr_rotateCounter = 0;
			break;
		}
		/* Did the drone get hit by a human?  It will not attack another
		 * drone, even in a different team! */
		if (plydaar[player].ply_hitflag
		    && plydaar[player].ply_gunman != plydaar[player].dr_currentTarget
		    && plydaar[plydaar[player].ply_gunman].dr_type != DRONE_NINJA
		    && plydaar[plydaar[player].ply_gunman].dr_type != DRONE_STANDARD) {
			if (plydaar[plydaar[player].ply_gunman].ply_team != plydaar[player].ply_team && teamflj) {
				/* player in a different team => attack */
				plydaar[player].dr_currentTarget = plydaar[player].ply_gunman;
				plydaar[player].dr_dir[0] = 0;
				plydaar[player].dr_targetLocked = 0;
				plydaar[player].dr_fieldIndex = 0;
				plydaar[player].dr_field[0].y = 0;
				plydaar[player].dr_upRotationCounter = 0;
				plydaar[player].dr_rotateCounter = 0;
			} else if (!teamflj) {
				/* no teams active => attack */
				plydaar[player].dr_currentTarget = plydaar[player].ply_gunman;
				plydaar[player].dr_dir[0] = 0;
				plydaar[player].dr_targetLocked = 0;
				plydaar[player].dr_fieldIndex = 0;
				plydaar[player].dr_field[0].y = 0;
				plydaar[player].dr_upRotationCounter = 0;
				plydaar[player].dr_rotateCounter = 0;
			}
		}
		/* BUG: the test order is wrong if target_player == -1.  Probably
		 * harmless on an Atari ST, but still a bug. */
		target_player = plydaar[player].dr_currentTarget;
		if (plydaar[target_player].ply_lives <= 0 || (teamflj && target_player < 0)) {
			plydaar[player].dr_dir[0] = 0;
			plydaar[player].dr_targetLocked = 0;
			plydaar[player].dr_upRotationCounter = 0;
			plydaar[player].dr_rotateCounter = 0;
			/* just move around */
			drchkdr(player, &drcanaa, &drcanaj, &drcai, &drcanan, 0, 0, 0);
			drgenjs(player);
			break;
		}
		if (drmove(player))
			break;
		drchkdr(player, &drcanaa, &drcanaj, &drcai, &drcanan, 0, 0, 0);
		drstand(player);
		drgenjs(player);
		break;
	}
}

/* ============ F57FA (game text 0x57fa) ============ */
/*
 * drone_move(player)
 */
drmove(player)
int player;
{
	/* could have been a forward motion or the fire button -- but it is not used */
	int joystickMaskAlwaysZero;

	joystickMaskAlwaysZero = 0x00;
	/* if there is a target, do not do anything here! */
	if (plydaar[player].dr_targetLocked)
		return(0);		/* handle the shot instead */
	/* An inactive ninja drone with no target and no plan is forcibly
	 * repositioned, probably to stop it getting stuck somewhere. */
	if (plydaar[player].dr_isInactive && !plydaar[player].dr_targetLocked
	    && plydaar[player].dr_type == DRONE_NINJA
	    && plydaar[player].dr_dir[0] == 0) {
		plydaar[player].dr_dir[0] = 0;
		plydaar[player].dr_fieldIndex = 0;
		plydaar[player].dr_isInactive = 0;
		plydaar[player].dr_upRotationCounter = 0;
		plydaar[player].dr_rotateCounter = 0;
		drchkdr(player, &drcanaa, &drcanaj, &drcai, &drcanan, 0, 0, 0);
		if (drcanaa)
			drsetps(player, 'n');
		else if (drcanaj)
			drsetps(player, 's');
		else if (drcai)
			drsetps(player, 'e');
		else if (drcanan)
			drsetps(player, 'w');
		return(0);
	}
	/* a rotation is pending -- just finish the rotation */
	if (plydaar[player].dr_rotateCounter > 0) {
		--plydaar[player].dr_rotateCounter;
		plyjoyz[player] = plydaar[player].dr_joystick;
		return(1);
	} else if (plydaar[player].dr_rotateCounter < 0) {
		/* not sure why a negative value is used as well, it makes no difference */
		++plydaar[player].dr_rotateCounter;
		plyjoyz[player] = plydaar[player].dr_joystick;
		return(1);
	}
	/* drone is inactive with no rotation pending (always true here) */
	if (plydaar[player].dr_isInactive && !plydaar[player].dr_rotateCounter) {
		/* now generate some semi-random motion */
		if (plydaar[player].ply_dir == PLAYER_DIR_NORTH || plydaar[player].ply_dir == PLAYER_DIR_EAST) {
			plydaar[player].dr_isInactive = 0;
			if (_rnd(256) & 1) {
				/* 50% chance to do a 90-degree right turn ((256/8)/4-1) */
				plydaar[player].dr_rotateCounter = 7;
				plyjoyz[player] = plydaar[player].dr_joystick = joystickMaskAlwaysZero | JOYSTICK_RIGHT;
			} else if (_rnd(256) & 1) {
				/* 25% chance to do a 90-degree left turn */
				plydaar[player].dr_rotateCounter = -7;
				plyjoyz[player] = plydaar[player].dr_joystick = joystickMaskAlwaysZero | JOYSTICK_LEFT;
			} else {
				/* 25% chance to do a 180-degree turn ((256/8)/2-2) */
				plydaar[player].dr_rotateCounter = 14;
				plyjoyz[player] = plydaar[player].dr_joystick = JOYSTICK_LEFT;
			}
		} else if (plydaar[player].ply_dir == PLAYER_DIR_SOUTH || plydaar[player].ply_dir == PLAYER_DIR_WEST) {
			plydaar[player].dr_isInactive = 0;
			if (_rnd(256) & 1) {
				/* 50% chance to do a 90-degree left turn */
				plydaar[player].dr_rotateCounter = -7;
				plyjoyz[player] = plydaar[player].dr_joystick = joystickMaskAlwaysZero | JOYSTICK_LEFT;
			} else if (_rnd(256) & 1) {
				/* 25% chance to do a 90-degree right turn */
				plydaar[player].dr_rotateCounter = 7;
				plyjoyz[player] = plydaar[player].dr_joystick = joystickMaskAlwaysZero | JOYSTICK_RIGHT;
			} else {
				/* 25% chance to do a 180-degree turn */
				plydaar[player].dr_rotateCounter = 14;
				plyjoyz[player] = plydaar[player].dr_joystick = JOYSTICK_RIGHT;
			}
		} else {
			/* the player is at an angle != 90 degrees */
			drfindm(player);
			plydaar[player].dr_isInactive = 0;
			return(0);
		}
		return(1);
	}
	/* An up-left or up-right turn is ongoing.  The drone only needs to be
	 * turned by 45 degrees, drone_generate_joystickdata() then continues the
	 * rotation until the drone is 90-degree aligned again. */
	if (plydaar[player].dr_upRotationCounter) {
		plyjoyz[player] = plydaar[player].dr_joystick;
		--plydaar[player].dr_upRotationCounter;
		return(1);
	}
	return(0);
}

/* ============ F5D4E (game text 0x5d4e) ============ */
/*
 * drone_check_directions(player, canNorthPtr, canSouthPtr, canEastPtr,
 *                        canWestPtr, useAltCoord, altYField, altXField)
 */
drchkdr(player, canNorthPtr, canSouthPtr, canEastPtr, canWestPtr, useAltCoord, altYField, altXField)
int player;
int *canNorthPtr, *canSouthPtr, *canEastPtr, *canWestPtr;
int useAltCoord, altYField, altXField;
{
	int y, x;
	int yField, xField;

	if (useAltCoord == 0) {
		y = plydaar[player].ply_y;
		x = plydaar[player].ply_x;
		yField = (y >> MAZE_FIELD_SHIFT) | 1;
		xField = (x >> MAZE_FIELD_SHIFT) | 1;
	} else {
		yField = altYField;
		xField = altXField;
	}
	*canNorthPtr = *canSouthPtr = *canEastPtr = *canWestPtr = 0;
	if (getmazd(yField - 1, xField, 0) == MAZE_FIELD_EMPTY)
		*canNorthPtr = 1;
	if (getmazd(yField + 1, xField, 0) == MAZE_FIELD_EMPTY)
		*canSouthPtr = 1;
	if (getmazd(yField, xField - 1, 0) == MAZE_FIELD_EMPTY)
		*canWestPtr = 1;
	if (getmazd(yField, xField + 1, 0) == MAZE_FIELD_EMPTY)
		*canEastPtr = 1;
}

/* ============ F5E5E (game text 0x5e5e) ============ */
/*
 * drone_sub_findMoveToTarget(player)
 */
drfindm(player)
int player;
{
	int targetDistanceY, targetDistanceX;
	int playerY, playerX, targetY, targetX, target_player;

	drneedn = drneedq = drneede = drneedt = 0;
	drcanaa = drcanaj = drcai = drcanan = 0;
	target_player = plydaar[player].dr_currentTarget;
	/* position of the drone */
	playerY = plydaar[player].ply_y;
	playerX = plydaar[player].ply_x;
	/* position of the target */
	targetY = plydaar[target_player].ply_y;
	targetX = plydaar[target_player].ply_x;
	plydaar[player].dr_targetLocked = 0;
	plydaar[player].dr_fireDirection = -1;
	/* distance between us and the target (a human would not have this info) */
	targetDistanceY = targetY - playerY;
	targetDistanceX = targetX - playerX;
	if (plydaar[target_player].ply_lives <= 0)	/* target is dead? */
		plydaar[player].dr_targetLocked = 0;	/* (already reset above) */
	/* Try to turn towards the target.  An extremely simple -- and unfair --
	 * way of finding a target in the maze. */
	drchkdr(player, &drcanaa, &drcanaj, &drcai, &drcanan, 0, 0, 0);
	if (targetDistanceY == 0) {		/* same Y position as the target? */
		if (targetDistanceX < 0)
			if (drcanan)		/* target is in the west */
				drneedt = 1;
			else if (targetDistanceX > 0 && drcai)
				drneede = 1;	/* target is in the east */
	}
	else if (targetDistanceX == 0) {	/* same X position as the target? */
		if (targetDistanceY < 0)
			if (drcanaa)		/* target is in the north */
				drneedn = 1;
			else if (targetDistanceY > 0 && drcanaj)
				drneedq = 1;	/* target is in the south */
	}
	else if (targetDistanceY < 0) {		/* target in the north */
		if (drcanaa)
			drneedn = 1;
		else if (targetDistanceX < 0 && drcanan)
			drneedt = 1;		/* north blocked, but also west */
		else if (targetDistanceX > 0 && drcai)
			drneede = 1;		/* north blocked, but also east */
	}
	else if (targetDistanceY > 0) {		/* target in the south */
		if (drcanaj)
			drneedq = 1;
		else if (targetDistanceX < 0 && drcanan)
			drneedt = 1;		/* south blocked, but also west */
		else if (targetDistanceX > 0 && drcai)
			drneede = 1;		/* south blocked, but also east */
	}
	/* no direct move found and no planned move either? */
	if (drneedn == 0 && drneedq == 0 && drneede == 0 && drneedt == 0 && plydaar[player].dr_dir[0] == 0) {
		/* fix the rotation of the drone */
		if (plydaar[player].ply_dir > PLAYER_DIR_NORTH && plydaar[player].ply_dir <= PLAYER_DIR_NORTHEAST && drcanaa) {
			plydaar[player].ply_dir = PLAYER_DIR_NORTH;
			drneedn = 1;
		}
		else if (plydaar[player].ply_dir > PLAYER_DIR_NORTHEAST && plydaar[player].ply_dir <= PLAYER_DIR_SOUTHEAST && drcai) {
			plydaar[player].ply_dir = PLAYER_DIR_EAST;
			drneede = 1;
		}
		else if (plydaar[player].ply_dir > PLAYER_DIR_SOUTHEAST && plydaar[player].ply_dir <= PLAYER_DIR_SOUTHWEST && drcanaj) {
			plydaar[player].ply_dir = PLAYER_DIR_SOUTH;
			drneedq = 1;
		}
		else if (plydaar[player].ply_dir > PLAYER_DIR_SOUTHWEST && plydaar[player].ply_dir <= PLAYER_DIR_NORTHWEST && drcanan) {
			plydaar[player].ply_dir = PLAYER_DIR_WEST;
			drneedt = 1;
		}
		else if (plydaar[player].ply_dir > PLAYER_DIR_NORTHWEST && plydaar[player].ply_dir < (PLAYER_DIR_NORTH + 256) && drcanaa) {
			plydaar[player].ply_dir = PLAYER_DIR_NORTH;
			drneedn = 1;
		}
	}
	/* is there a plan?  Then set the direction based on our checks above */
	if (plydaar[player].dr_dir[0] == 0) {
		if (drneedn) {
			plydaar[player].ply_dir = PLAYER_DIR_NORTH;
			drcanaj = drcai = drcanan = 0;
			drcanaa = 1;
		}
		else if (drneedq) {
			plydaar[player].ply_dir = PLAYER_DIR_SOUTH;
			drcanaa = drcai = drcanan = 0;
			drcanaj = 1;
		}
		else if (drneede) {
			plydaar[player].ply_dir = PLAYER_DIR_EAST;
			drcanaa = drcanaj = drcanan = 0;
			drcai = 1;
		}
		else if (drneedt) {
			plydaar[player].ply_dir = PLAYER_DIR_WEST;
			drcanaa = drcanaj = drcai = 0;
			drcanan = 1;
		}
	}
}

/* ============ F6400 (game text 0x6400) ============ */
/*
 * drone_sub_ninja(player)
 */
drninja(player)
int player;
{
	int unused_1, unused_2, unused_3, unused_4, unused_5, unused_6;
	int deltaY, deltaX, playerFieldY, playerFieldX, targetFieldY, targetFieldX;
	int unused_7, unused_8;
	int fieldIndex, target_player;

	drneedn = drneedq = drneede = drneedt = 0;
	target_player = plydaar[player].dr_currentTarget;
	/* position of the player */
	playerFieldY = (plydaar[player].ply_y >> MAZE_FIELD_SHIFT) | 1;
	playerFieldX = (plydaar[player].ply_x >> MAZE_FIELD_SHIFT) | 1;
	/* position of the target */
	targetFieldY = (plydaar[target_player].ply_y >> MAZE_FIELD_SHIFT) | 1;
	targetFieldX = (plydaar[target_player].ply_x >> MAZE_FIELD_SHIFT) | 1;
	/* distance between us and the target (a human would not have this info) */
	deltaY = targetFieldY - playerFieldY;
	deltaX = targetFieldX - playerFieldX;
	drchkdr(player, &drcanaa, &drcanaj, &drcai, &drcanan, 0, 0, 0);
	/* Without a plan (!dr_dir[0]) do the same search as the standard drone;
	 * if that is not possible, make a plan how to get to the target. */
	if (deltaY == 0 && plydaar[player].dr_dir[0] == 0) {
		if (deltaX < 0) {
			if (drcanan) {
				drneedt = 1;
				if (drviswe(player, 0, 0)) {
					if (draim2t(player))
						plydaar[player].dr_targetLocked = 1;
					else if (plydaar[player].dr_targetLocked)
						drfindm(player);
				}
				else if (plydaar[player].dr_targetLocked)
					drfindm(player);
			}
			else {
				/* the drone wants to go west, but cannot */
				if (drnplan(player, 'w'))
					;
				else if ((_rnd(256) & 1) && drnnort(player, 'w'))
					;
				else if (drnnort(player, 'e'))
					;
				else if (drnnort(player, 'w'))
					;
				else if (drnsout(player, 'w'))
					;
				else if (drneast(player, 'n') == 0)
					drneast(player, 's');
			}
		}
		else if (deltaX > 0) {
			if (drcai) {
				drneede = 1;
				if (drvisea(player, 0, 0)) {
					if (draim2t(player))
						plydaar[player].dr_targetLocked = 1;
					else if (plydaar[player].dr_targetLocked)
						drfindm(player);
				}
				else if (plydaar[player].dr_targetLocked)
					drfindm(player);
			}
			else {
				/* the drone wants to go east, but cannot */
				if (drnplan(player, 'e'))
					;
				else if ((_rnd(256) & 1) && drnnort(player, 'e'))
					;
				else if (drnnort(player, 'w'))
					;
				else if (drnnort(player, 'e'))
					;
				else if (drnsout(player, 'e'))
					;
				else if (drnwest(player, 'n') == 0)
					drnwest(player, 's');
			}
		}
	}
	else if (deltaX == 0 && plydaar[player].dr_dir[0] == 0) {
		if (deltaY < 0) {
			if (drcanaa) {
				drneedn = 1;
				if (drvisno(player, 0, 0)) {
					if (draim2t(player))
						plydaar[player].dr_targetLocked = 1;
					else if (plydaar[player].dr_targetLocked)
						drfindm(player);
				}
				else if (plydaar[player].dr_targetLocked)
					drfindm(player);
			}
			else {
				/* the drone wants to go north, but cannot */
				if (drnplan(player, 'n'))
					;
				else if ((_rnd(256) & 1) && drnwest(player, 's'))
					;
				else if (drnwest(player, 'n'))
					;
				else if (drnwest(player, 's'))
					;
				else if (drneast(player, 'n'))
					;
				else if (drnsout(player, 'e') == 0)
					drnsout(player, 'w');
			}
		}
		else if (deltaY > 0) {
			if (drcanaj) {
				drneedq = 1;
				if (drvisso(player, 0, 0)) {
					if (draim2t(player))
						plydaar[player].dr_targetLocked = 1;
					else if (plydaar[player].dr_targetLocked)
						drfindm(player);
				}
				else if (plydaar[player].dr_targetLocked)
					drfindm(player);
			}
			else {
				/* the drone wants to go south, but cannot */
				if (drnplan(player, 's'))
					;
				else if ((_rnd(256) & 1) && drneast(player, 'n'))
					;
				else if (drneast(player, 's'))
					;
				else if (drneast(player, 'n'))
					;
				else if (drnwest(player, 's'))
					;
				else if (drnnort(player, 'e') == 0)
					drnnort(player, 'w');
			}
		}
	}
	else if (deltaY < 0 && plydaar[player].dr_dir[0] == 0) {
		if (plydaar[player].dr_targetLocked)
			drfindm(player);
		else if (drcanaa)
			drneedn = 1;
		else if (deltaX < 0 && drcanan)
			drneedt = 1;
		else if (deltaX > 0 && drcai)
			drneede = 1;
		else if (drcanaa == 0 && deltaX > 0 && drcai == 0) {
			if ((_rnd(256) & 1) && drnwest(player, 's'))
				;
			else if (drnwest(player, 'n'))
				;
			else if (drnwest(player, 's'))
				;
			else if (drnsout(player, 'e'))
				;
			else
				drnsout(player, 'w');
		}
		else if (drcanaa == 0 && deltaX < 0 && drcanan == 0) {
			if ((_rnd(256) & 1) && drneast(player, 's'))
				;
			else if (drneast(player, 'n'))
				;
			else if (drneast(player, 's'))
				;
			else if (drnsout(player, 'w'))
				;
			else
				drnsout(player, 'e');
		}
	}
	else if (deltaY > 0 && plydaar[player].dr_dir[0] == 0) {
		if (plydaar[player].dr_targetLocked)
			drfindm(player);
		else if (drcanaj)
			drneedq = 1;
		else if (deltaX < 0 && drcanan)
			drneedt = 1;
		else if (deltaX > 0 && drcai)
			drneede = 1;
		else if (drcanaj == 0 && deltaX < 0 && drcanan == 0) {
			if ((_rnd(256) & 1) && drneast(player, 'n'))
				;
			else if (drneast(player, 's'))
				;
			else if (drneast(player, 'n'))
				;
			else if (drnnort(player, 'e'))
				;
			else
				drnnort(player, 'w');
		}
		else if (drcanaj == 0 && deltaX > 0 && drcai == 0) {
			if ((_rnd(256) & 1) && drnwest(player, 'n'))
				;
			else if (drnwest(player, 's'))
				;
			else if (drnwest(player, 'n'))
				;
			else if (drnnort(player, 'w'))
				;
			else
				drnnort(player, 'e');
		}
	}
	/* Does the drone have a plan?  Execute that plan! */
	if (plydaar[player].dr_dir[0]) {
		/* current position in our action list */
		fieldIndex = plydaar[player].dr_fieldIndex;
		/* did the player reach the destination field? */
		if (plydaar[player].dr_field[(long) fieldIndex].y == playerFieldY && plydaar[player].dr_field[(long) fieldIndex].x == playerFieldX) {
			/* then step on to the next position */
			fieldIndex = ++plydaar[player].dr_fieldIndex;
			plydaar[player].dr_fieldResetTimer = 0;
		}
		/* after 78 steps we time out and give up */
		if (plydaar[player].dr_fieldResetTimer++ > 78) {
			plydaar[player].dr_field[(long) fieldIndex].y = 0;
			plydaar[player].dr_fieldResetTimer = 0;
		}
		if (plydaar[player].dr_field[(long) fieldIndex].y == 0 || plydaar[player].dr_dir[(long) fieldIndex] == -1) {
			/* reset the motion plan */
			plydaar[player].dr_dir[0] = 0;
			plydaar[player].dr_fieldIndex = 0;
			plydaar[player].dr_upRotationCounter = 0;
			plydaar[player].dr_rotateCounter = 0;
			/* take the last destination as our target destination */
			if (fieldIndex > 0) {
				if (plydaar[player].dr_dir[(long) (fieldIndex - 1)] == (PLAYER_DIR_NORTH + 256))
					drneedn = 1;
				else if (plydaar[player].dr_dir[(long) (fieldIndex - 1)] == PLAYER_DIR_EAST)
					drneede = 1;
				else if (plydaar[player].dr_dir[(long) (fieldIndex - 1)] == PLAYER_DIR_SOUTH)
					drneedq = 1;
				else if (plydaar[player].dr_dir[(long) (fieldIndex - 1)] == PLAYER_DIR_WEST)
					drneedt = 1;
			}
			else {
				/* BUG: identical to the block above, but here fieldIndex-1 == -1 */
				if (plydaar[player].dr_dir[(long) (fieldIndex - 1)] == (PLAYER_DIR_NORTH + 256))
					drneedn = 1;
				else if (plydaar[player].dr_dir[(long) (fieldIndex - 1)] == PLAYER_DIR_EAST)
					drneede = 1;
				else if (plydaar[player].dr_dir[(long) (fieldIndex - 1)] == PLAYER_DIR_SOUTH)
					drneedq = 1;
				else if (plydaar[player].dr_dir[(long) (fieldIndex - 1)] == PLAYER_DIR_WEST)
					drneedt = 1;
			}
		}
		else {
			if (plydaar[player].dr_dir[(long) fieldIndex] == (PLAYER_DIR_NORTH + 256) && drcanaa) {
				/* plan: going north (and the player can go north) */
				if (fieldIndex == 0 && plydaar[player].ply_dir != PLAYER_DIR_NORTH)
					drsetps(player, 'n');
				drneedn = 1;
				if (deltaX == 0 && deltaY < 0) {
					if (drvisno(player, 0, 0)) {	/* can we see the target? */
						if (draim2t(player)) {	/* yes => aim and lock */
							plydaar[player].dr_targetLocked = 1;
							/* reset the motion plan */
							plydaar[player].dr_dir[0] = 0;
							plydaar[player].dr_fieldIndex = 0;
							plydaar[player].dr_upRotationCounter = 0;
							plydaar[player].dr_rotateCounter = 0;
						}
						else if (plydaar[player].dr_targetLocked)
							drfindm(player);
					}
					else if (plydaar[player].dr_targetLocked)
						drfindm(player);
				}
			}
			else if (plydaar[player].dr_dir[(long) fieldIndex] == PLAYER_DIR_EAST && drcai) {
				/* plan: going east (and the player can go east) */
				if (fieldIndex == 0 && plydaar[player].ply_dir != PLAYER_DIR_EAST)
					drsetps(player, 'e');
				drneede = 1;
				if (deltaY == 0 && deltaX > 0) {
					if (drvisea(player, 0, 0)) {
						if (draim2t(player)) {
							plydaar[player].dr_targetLocked = 1;
							plydaar[player].dr_dir[0] = 0;
							plydaar[player].dr_fieldIndex = 0;
							plydaar[player].dr_upRotationCounter = 0;
							plydaar[player].dr_rotateCounter = 0;
						}
						else if (plydaar[player].dr_targetLocked)
							drfindm(player);
					}
					else if (plydaar[player].dr_targetLocked)
						drfindm(player);
				}
			}
			else if (plydaar[player].dr_dir[(long) fieldIndex] == PLAYER_DIR_SOUTH && drcanaj) {
				/* plan: going south (and the player can go south) */
				if (plydaar[player].ply_dir != PLAYER_DIR_SOUTH && fieldIndex == 0)
					drsetps(player, 's');
				drneedq = 1;
				if (deltaX == 0 && deltaY > 0) {
					if (drvisso(player, 0, 0)) {
						if (draim2t(player)) {
							plydaar[player].dr_targetLocked = 1;
							plydaar[player].dr_dir[0] = 0;
							plydaar[player].dr_fieldIndex = 0;
							plydaar[player].dr_upRotationCounter = 0;
							plydaar[player].dr_rotateCounter = 0;
						}
						else if (plydaar[player].dr_targetLocked)
							drfindm(player);
					}
					else if (plydaar[player].dr_targetLocked)
						drfindm(player);
				}
			}
			else if (plydaar[player].dr_dir[(long) fieldIndex] == PLAYER_DIR_WEST && drcanan) {
				/* plan: going west (and the player can go west) */
				if (plydaar[player].ply_dir != PLAYER_DIR_WEST && fieldIndex == 0)
					drsetps(player, 'w');
				drneedt = 1;
				if (deltaY == 0 && deltaX < 0) {
					if (drviswe(player, 0, 0)) {
						if (draim2t(player)) {
							plydaar[player].dr_targetLocked = 1;
							plydaar[player].dr_dir[0] = 0;
							plydaar[player].dr_fieldIndex = 0;
							plydaar[player].dr_upRotationCounter = 0;
							plydaar[player].dr_rotateCounter = 0;
						}
						else if (plydaar[player].dr_targetLocked)
							drfindm(player);
					}
					else if (plydaar[player].dr_targetLocked)
						drfindm(player);
				}
			}
		}
	}
	/* set up the variables for the joystick movement generation code */
	if (drneedn) {
		drcanaj = drcai = drcanan = 0;
		drcanaa = 1;
	}
	else if (drneedq) {
		drcanaa = drcai = drcanan = 0;
		drcanaj = 1;
	}
	else if (drneede) {
		drcanaa = drcanaj = drcanan = 0;
		drcai = 1;
	}
	else if (drneedt) {
		drcanaa = drcanaj = drcai = 0;
		drcanan = 1;
	}
}

/* ============ F77C4 (game text 0x77c4) ============ */
/*
 * drone_generate_joystickdata(player)
 */
drgenjs(player)
int player;
{
	int dir;

	dir = plydaar[player].ply_dir;
	if (plydaar[player].dr_targetLocked) {
		/* a target is locked: don't do anything but shoot! */
		plyjoyz[player] = JOYSTICK_BUTTON;
	/* Generate motion in the direction the player is facing, if that
	 * direction is possible.  A target drone always goes straight on, the
	 * others try to go around a corner if there is a chance to do so. */
	} else if (dir == PLAYER_DIR_NORTH && drcanaa) {
		if (plydaar[player].dr_type == DRONE_TARGET)
			drmvup(player);
		else if (drcai)	/* tendency to go east, tested first */
			drmvupr(player);
		else if (drcanan)
			drmvupl(player);
		else
			drmvup(player);
	} else if (dir == PLAYER_DIR_EAST && drcai) {
		if (plydaar[player].dr_type == DRONE_TARGET)
			drmvup(player);
		else if (drcanaj)	/* tendency to go south, tested first */
			drmvupr(player);
		else if (drcanaa)
			drmvupl(player);
		else
			drmvup(player);
	} else if (dir == PLAYER_DIR_SOUTH && drcanaj) {
		if (plydaar[player].dr_type == DRONE_TARGET)
			drmvup(player);
		else if (drcai)	/* tendency to go east, tested first */
			drmvupl(player);
		else if (drcanan)
			drmvupr(player);
		else
			drmvup(player);
	} else if (dir == PLAYER_DIR_WEST && drcanan) {
		if (plydaar[player].dr_type == DRONE_TARGET)
			drmvup(player);
		else if (drcanaj)	/* tendency to go south, tested first */
			drmvupl(player);
		else if (drcanaa)
			drmvupr(player);
		else
			drmvup(player);
	/* The drone faces a direction that is not possible.  Try to turn
	 * left/right -- and if that does not work either: turn around. */
	} else if (dir == PLAYER_DIR_NORTH && !drcanaa) {
		if (drcai)		/* tendency to go east, tested first */
			drmvupr(player);
		else if (drcanan)
			drmvupl(player);
		else
			drturna(player);
	} else if (dir == PLAYER_DIR_EAST && !drcai) {
		if (drcanaa)		/* tendency to go north, tested first */
			drmvupl(player);
		else if (drcanaj)
			drmvupr(player);
		else
			drturna(player);
	} else if (dir == PLAYER_DIR_SOUTH && !drcanaj) {
		if (drcai)		/* tendency to go east, tested first */
			drmvupl(player);
		else if (drcanan)
			drmvupr(player);
		else
			drturna(player);
	} else if (dir == PLAYER_DIR_WEST && !drcanan) {
		if (drcanaa)		/* tendency to go north, tested first */
			drmvupr(player);
		else if (drcanaj)
			drmvupl(player);
		else
			drturna(player);
	}
}

/* ============ F7B36 (game text 0x7b36) ============ */
/*
 * drone_aim2target(player)
 */
draim2t(player)
int player;
{
	/* the four field coordinates are computed but never used -- leftovers */
	int targetFieldY;
	int targetFieldX;
	int playerFieldY;
	int playerFieldX;
	int unused_1;
	int deltaY;
	int deltaX;
	int unused_2;
	int target_player;

	unused_1 = 0;
	target_player = plydaar[player].dr_currentTarget;
	targetFieldY = (plydaar[target_player].ply_y >> MAZE_FIELD_SHIFT) | 1;
	targetFieldX = (plydaar[target_player].ply_x >> MAZE_FIELD_SHIFT) | 1;
	playerFieldY = (plydaar[player].ply_y >> MAZE_FIELD_SHIFT) | 1;
	playerFieldX = (plydaar[player].ply_x >> MAZE_FIELD_SHIFT) | 1;
	deltaY = plydaar[target_player].ply_y - plydaar[player].ply_y;
	deltaX = plydaar[target_player].ply_x - plydaar[player].ply_x;
	/* target too far away (a bit more than 3 fields), or the target is dead? */
	if ((deltaY < 0 ? -deltaY : deltaY) > 800 || (deltaX < 0 ? -deltaX : deltaX) > 800 || plydaar[target_player].ply_lives <= 0)
		return(0);
	/* Without a target to fire at, the fire direction matches the moving
	 * direction.  This field is only set, never read. */
	if (!plydaar[player].dr_targetLocked)
		plydaar[player].dr_fireDirection = plydaar[player].ply_dir;
	/* aim for the target player */
	plydaar[player].ply_dir = drdlt2d(deltaY, deltaX);
	return(1);
}

/* ============ F7CEE (game text 0x7cee) ============ */
/*
 * drone_delta_into_direction(deltaY, deltaX)
 */
drdlt2d(deltaY, deltaX)
int deltaY, deltaX;
{
	int deltaYIsPositive;
	int deltaXIsPositive;
	int angle;

	deltaYIsPositive = (deltaY >= 0);
	if (deltaY < 0)
		deltaY = -deltaY;
	deltaXIsPositive = (deltaX >= 0);
	if (deltaX < 0)
		deltaX = -deltaX;
	if (deltaX <= deltaY)
		angle = drangw[mulsdiv(32, deltaX, deltaY)];
	else
		angle = 64 - drangw[mulsdiv(32, deltaY, deltaX)];
	/* generate the angle for one of the 4 quadrants */
	switch (2 * deltaYIsPositive + deltaXIsPositive) {
	case 0:
		angle += 128;
		break;
	case 1:
		angle = 128 - angle;
		break;
	case 2:
		angle = 256 - angle;
		break;
	case 3:
		break;
	}
	/* Flip the angle so that it is a normal angle like everywhere else in the
	 * app (0 = north).  BTW: deltaY == deltaX == 0 results in 128. */
	return((128 - angle) & 255);
}

/* ============ F7E06 (game text 0x7e06) ============ */
/*
 * drone_isTargetIsVisibleNorth(player, fieldY, fieldX)
 */
drvisno(player, fieldY, fieldX)
int player, fieldY, fieldX;
{
	int targetFieldY;
	int targetFieldX;
	unsigned playerFieldY, playerFieldX, target_player;

	target_player = plydaar[player].dr_currentTarget;
	if (plydaar[target_player].ply_lives <= 0)	/* target is dead */
		return(0);
	targetFieldY = (plydaar[target_player].ply_y >> MAZE_FIELD_SHIFT) | 1;
	targetFieldX = (plydaar[target_player].ply_x >> MAZE_FIELD_SHIFT) | 1;
	if (fieldY)
		playerFieldY = fieldY;
	else
		playerFieldY = (plydaar[player].ply_y >> MAZE_FIELD_SHIFT) | 1;
	if (fieldX)
		playerFieldX = fieldX;
	else
		playerFieldX = (plydaar[player].ply_x >> MAZE_FIELD_SHIFT) | 1;
	/* not the same X field, or the target is behind the player? */
	if (targetFieldX != playerFieldX || playerFieldY < targetFieldY)
		return(0);
	else if (playerFieldY <= 1)			/* left the maze? */
		return(0);
	if (targetFieldX == playerFieldX && targetFieldY == playerFieldY)
		return(1);				/* already on the same field */
	/* scan up until we either find the player or a wall */
	while (getmazd(playerFieldY - 1, playerFieldX, 0) == MAZE_FIELD_EMPTY && targetFieldY != playerFieldY)
		if ((playerFieldY -= 2) == 0)
			break;	/* not needed: the maze is surrounded by walls */
	if (targetFieldY != playerFieldY)		/* did we find the target? */
		return(0);
	else
		return(1);
}

/* ============ F7F80 (game text 0x7f80) ============ */
/*
 * drone_isTargetIsVisibleSouth(player, fieldY, fieldX)
 */
drvisso(player, fieldY, fieldX)
int player, fieldY, fieldX;
{
	int targetFieldY;
	int targetFieldX;
	unsigned playerFieldY, playerFieldX, target_player;

	target_player = plydaar[player].dr_currentTarget;
	if (plydaar[target_player].ply_lives <= 0)	/* target is dead */
		return(0);
	targetFieldY = (plydaar[target_player].ply_y >> MAZE_FIELD_SHIFT) | 1;
	targetFieldX = (plydaar[target_player].ply_x >> MAZE_FIELD_SHIFT) | 1;
	if (fieldY)
		playerFieldY = fieldY;
	else
		playerFieldY = (plydaar[player].ply_y >> MAZE_FIELD_SHIFT) | 1;
	if (fieldX)
		playerFieldX = fieldX;
	else
		playerFieldX = (plydaar[player].ply_x >> MAZE_FIELD_SHIFT) | 1;
	/* not the same X field, or the target is behind the player? */
	if (targetFieldX != playerFieldX || playerFieldY > targetFieldY)
		return(0);
	else if (playerFieldY > MAZE_MAX_SIZE - 1)	/* left the maze? */
		return(0);
	if (targetFieldX == playerFieldX && targetFieldY == playerFieldY)
		return(1);				/* already on the same field */
	/* scan down until we either find the player or a wall */
	while (getmazd(playerFieldY + 1, playerFieldX, 0) == MAZE_FIELD_EMPTY && targetFieldY != playerFieldY)
		if ((playerFieldY += 2) > MAZE_MAX_SIZE - 1)
			break;	/* not needed: the maze is surrounded by walls */
	if (targetFieldY != playerFieldY)		/* did we find the target? */
		return(0);
	else
		return(1);
}

/* ============ F80FE (game text 0x80fe) ============ */
/*
 * drone_isTargetIsVisibleEast(player, fieldY, fieldX)
 */
drvisea(player, fieldY, fieldX)
int player, fieldY, fieldX;
{
	int targetFieldY;
	int targetFieldX;
	unsigned playerFieldY, playerFieldX, target_player;

	target_player = plydaar[player].dr_currentTarget;
	if (plydaar[target_player].ply_lives <= 0)	/* target is dead */
		return(0);
	targetFieldX = (plydaar[target_player].ply_x >> MAZE_FIELD_SHIFT) | 1;
	targetFieldY = (plydaar[target_player].ply_y >> MAZE_FIELD_SHIFT) | 1;
	if (fieldY)
		playerFieldY = fieldY;
	else
		playerFieldY = (plydaar[player].ply_y >> MAZE_FIELD_SHIFT) | 1;
	if (fieldX)
		playerFieldX = fieldX;
	else
		playerFieldX = (plydaar[player].ply_x >> MAZE_FIELD_SHIFT) | 1;
	/* not the same Y field, or the target is behind the player? */
	if (targetFieldY != playerFieldY || targetFieldX < playerFieldX)
		return(0);
	else if (playerFieldX > MAZE_MAX_SIZE - 1)	/* left the maze? */
		return(0);
	if (targetFieldX == playerFieldX && targetFieldY == playerFieldY)
		return(1);				/* already on the same field */
	/* scan right until we either find the player or a wall */
	while (getmazd(playerFieldY, playerFieldX + 1, 0) == MAZE_FIELD_EMPTY && targetFieldX != playerFieldX)
		if ((playerFieldX += 2) > MAZE_MAX_SIZE - 1)
			break;	/* not needed: the maze is surrounded by walls */
	if (targetFieldX != playerFieldX)		/* did we find the target? */
		return(0);
	else
		return(1);
}

/* ============ F827C (game text 0x827c) ============ */
/*
 * drone_isTargetIsVisibleWest(player, fieldY, fieldX)
 */
drviswe(player, fieldY, fieldX)
int player, fieldY, fieldX;
{
	int targetFieldY;
	int targetFieldX;
	unsigned playerFieldY, playerFieldX, target_player;

	target_player = plydaar[player].dr_currentTarget;
	if (plydaar[target_player].ply_lives <= 0)	/* target is dead */
		return(0);
	targetFieldX = (plydaar[target_player].ply_x >> MAZE_FIELD_SHIFT) | 1;
	targetFieldY = (plydaar[target_player].ply_y >> MAZE_FIELD_SHIFT) | 1;
	if (fieldY)
		playerFieldY = fieldY;
	else
		playerFieldY = (plydaar[player].ply_y >> MAZE_FIELD_SHIFT) | 1;
	if (fieldX)
		playerFieldX = fieldX;
	else
		playerFieldX = (plydaar[player].ply_x >> MAZE_FIELD_SHIFT) | 1;
	/* not the same Y field, or the target is behind the player? */
	if (targetFieldY != playerFieldY || playerFieldX < targetFieldX)
		return(0);
	else if (playerFieldX <= 1)			/* left the maze? */
		return(0);
	if (targetFieldX == playerFieldX && targetFieldY == playerFieldY)
		return(1);				/* already on the same field */
	/* scan left until we either find the player or a wall */
	while (getmazd(playerFieldY, playerFieldX - 1, 0) == MAZE_FIELD_EMPTY && targetFieldX != playerFieldX)
		if ((playerFieldX -= 2) == 0)
			break;	/* not needed: the maze is surrounded by walls */
	if (targetFieldX != playerFieldX)		/* did we find the target? */
		return(0);
	else
		return(1);
}

/* ============ F83F6 (game text 0x83f6) ============ */
/*
 * drone_set_position(player, viewCompassDirChar)
 */
drsetps(player, viewCompassDirChar)
int player, viewCompassDirChar;
{
	int playerFieldY;
	int playerFieldX;

	playerFieldY = (plydaar[player].ply_y >> MAZE_FIELD_SHIFT) | 1;
	playerFieldX = (plydaar[player].ply_x >> MAZE_FIELD_SHIFT) | 1;
	switch (viewCompassDirChar) {
	case 'n':
		plydaar[player].ply_dir = PLAYER_DIR_NORTH;
		plydaar[player].ply_y = playerFieldY << MAZE_FIELD_SHIFT;
		plydaar[player].ply_x = playerFieldX << MAZE_FIELD_SHIFT;
		setobj(player, plydaar[player].ply_y, plydaar[player].ply_x);
		plydaar[player].ply_plist = MAZE_FIELD_EMPTY;
		drcanaj = drcai = drcanan = 0;
		drcanaa = 1;
		break;
	case 's':
		plydaar[player].ply_dir = PLAYER_DIR_SOUTH;
		plydaar[player].ply_y = playerFieldY << MAZE_FIELD_SHIFT;
		plydaar[player].ply_x = playerFieldX << MAZE_FIELD_SHIFT;
		setobj(player, plydaar[player].ply_y, plydaar[player].ply_x);
		plydaar[player].ply_plist = MAZE_FIELD_EMPTY;
		drcanaa = drcai = drcanan = 0;
		drcanaj = 1;
		break;
	case 'e':
		plydaar[player].ply_dir = PLAYER_DIR_EAST;
		plydaar[player].ply_y = playerFieldY << MAZE_FIELD_SHIFT;
		plydaar[player].ply_x = playerFieldX << MAZE_FIELD_SHIFT;
		setobj(player, plydaar[player].ply_y, plydaar[player].ply_x);
		plydaar[player].ply_plist = MAZE_FIELD_EMPTY;
		drcanaa = drcanaj = drcanan = 0;
		drcai = 1;
		break;
	case 'w':
		plydaar[player].ply_dir = PLAYER_DIR_WEST;
		plydaar[player].ply_y = playerFieldY << MAZE_FIELD_SHIFT;
		plydaar[player].ply_x = playerFieldX << MAZE_FIELD_SHIFT;
		setobj(player, plydaar[player].ply_y, plydaar[player].ply_x);
		plydaar[player].ply_plist = MAZE_FIELD_EMPTY;
		drcanaa = drcanaj = drcai = 0;
		drcanan = 1;
		break;
	default:
		return(0);
	}
}

/* ============ F8734 (game text 0x8734) ============ */
/*
 * drone_sub_standard(player)
 */
drstand(player)
int player;
{
	int playerFieldY;
	int playerFieldX;
	int targetFieldY;
	int targetFieldX;
	int targetDistanceY;
	int targetDistanceX;
	int target_player;

	/* The target is either the player that shot this standard drone (only
	 * humans will be a target) or the current target. */
	/*
	 * BUG: this should be &&, not ||.  As written the condition can never
	 * be false -- dr_type cannot equal both constants -- so the guard
	 * collapses to just ply_hitflag and a drone that shot this drone
	 * becomes its target, which is exactly what the comment above rules
	 * out.  See BUGS.md #5.
	 */
	if (plydaar[player].ply_hitflag && (plydaar[plydaar[player].ply_gunman].dr_type != DRONE_NINJA ||
					    plydaar[plydaar[player].ply_gunman].dr_type != DRONE_STANDARD))
		target_player = plydaar[player].ply_gunman;
	else
		target_player = plydaar[player].dr_currentTarget;
	/* position of the player */
	playerFieldY = (plydaar[player].ply_y >> MAZE_FIELD_SHIFT) | 1;
	playerFieldX = (plydaar[player].ply_x >> MAZE_FIELD_SHIFT) | 1;
	/* position of the target */
	targetFieldY = (plydaar[target_player].ply_y >> MAZE_FIELD_SHIFT) | 1;
	targetFieldX = (plydaar[target_player].ply_x >> MAZE_FIELD_SHIFT) | 1;
	/* distance between us and the target (a human would not have this info) */
	targetDistanceY = targetFieldY - playerFieldY;
	targetDistanceX = targetFieldX - playerFieldX;
	/* was the player hit right now?  Change the direction _now_ */
	if (plydaar[player].ply_hitflag) {
		plydaar[player].ply_dir = drdlt2d(targetDistanceY, targetDistanceX);
	} else if (targetDistanceY == 0) {
		if (targetDistanceX < 0) {		/* target is in the west */
			if (drviswe(player, 0, 0)) {
				if (draim2t(player))
					plydaar[player].dr_targetLocked = 1;
				else if (plydaar[player].dr_targetLocked) {
					drfindm(player);
					plydaar[player].dr_targetLocked = 0;
				}
			} else if (plydaar[player].dr_targetLocked) {
				drfindm(player);
				plydaar[player].dr_targetLocked = 0;
			}
		} else if (targetDistanceX > 0) {	/* target is in the east */
			if (drvisea(player, 0, 0)) {
				if (draim2t(player))
					plydaar[player].dr_targetLocked = 1;
				else if (plydaar[player].dr_targetLocked) {
					drfindm(player);
					plydaar[player].dr_targetLocked = 0;
				}
			} else if (plydaar[player].dr_targetLocked) {
				drfindm(player);
				plydaar[player].dr_targetLocked = 0;
			}
		}
	} else if (targetDistanceX == 0) {
		if (targetDistanceY < 0) {		/* target is in the north */
			if (drvisno(player, 0, 0)) {
				if (draim2t(player))
					plydaar[player].dr_targetLocked = 1;
				else if (plydaar[player].dr_targetLocked) {
					drfindm(player);
					plydaar[player].dr_targetLocked = 0;
				}
			} else if (plydaar[player].dr_targetLocked) {
				drfindm(player);
				plydaar[player].dr_targetLocked = 0;
			}
		} else if (targetDistanceY > 0) {	/* target is in the south */
			if (drvisso(player, 0, 0)) {
				if (draim2t(player))
					plydaar[player].dr_targetLocked = 1;
				else if (plydaar[player].dr_targetLocked) {
					drfindm(player);
					plydaar[player].dr_targetLocked = 0;
				}
			} else if (plydaar[player].dr_targetLocked) {
				drfindm(player);
				plydaar[player].dr_targetLocked = 0;
			}
		}
	} else if (plydaar[player].dr_targetLocked) {
		/* lost track of our target => reset and search again */
		plydaar[player].dr_targetLocked = 0;
		drfindm(player);
	}
}

/* ============ F8BE0 (game text 0x8be0) ============ */
/* drone_sub_ninja_plan */
drnplan(player, wantedDirChar)
int player;
int wantedDirChar;
{
	int canNorth, canSouth, canEast, canWest;
	int unusedField1, unusedField2, unusedField3, unusedField4;
	int targetFieldY, targetFieldX, playerFieldY, playerFieldX, target_player;

	target_player = plydaar[player].dr_currentTarget;
	targetFieldY = (plydaar[target_player].ply_y >> MAZE_FIELD_SHIFT) | 1;
	targetFieldX = (plydaar[target_player].ply_x >> MAZE_FIELD_SHIFT) | 1;
	playerFieldY = (plydaar[player].ply_y >> MAZE_FIELD_SHIFT) | 1;
	playerFieldX = (plydaar[player].ply_x >> MAZE_FIELD_SHIFT) | 1;
	plydaar[player].dr_fieldIndex = 0;
	plydaar[player].dr_upRotationCounter = 0;
	plydaar[player].dr_rotateCounter = 0;
	plydaar[player].dr_dir[0] = 0;
	plydaar[player].dr_field[0].y = 0;
	drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 0, 0, 0);
	if (wantedDirChar == 'n') {
		if (canWest) {
			plydaar[player].dr_dir[0] = PLAYER_DIR_WEST;
			do {
				drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
				if (canWest == 0)
					break;
				playerFieldX -= 2;
				if (playerFieldX <= 0)
					break;
				drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
				if (canSouth == 0 && canNorth == 0 && canWest == 0) {	/* dead end? */
					playerFieldX = (plydaar[player].ply_x >> MAZE_FIELD_SHIFT) | 1;	/* reset the position and exit */
					break;
				}
				if (canNorth) {
					plydaar[player].dr_field[0].y = playerFieldY;
					plydaar[player].dr_field[0].x = playerFieldX;
					plydaar[player].dr_dir[1] = PLAYER_DIR_NORTH+256;
					do {
						drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
						if (canNorth == 0) {
							playerFieldY = plydaar[player].dr_field[0].y;
							break;
						}
						playerFieldY -= 2;
						if (playerFieldY <= 0) {
							playerFieldY = plydaar[player].dr_field[0].y;
							break;
						}
						drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
						if (canWest == 0 && canNorth == 0 && canEast == 0) {	/* dead end? */
							playerFieldY = plydaar[player].dr_field[0].y;
							break;
						} else if (canNorth) {
							if (drvisno(player, playerFieldY, playerFieldX)) {
								plydaar[player].dr_field[1].y = playerFieldY;
								plydaar[player].dr_field[1].x = playerFieldX;
								plydaar[player].dr_field[2].y = 0;
								plydaar[player].dr_dir[2] = -1;
								return (YES);
							}
						}
						if (canEast) {
							plydaar[player].dr_field[1].y = playerFieldY;
							plydaar[player].dr_field[1].x = playerFieldX;
							plydaar[player].dr_field[2].y = 0;
							plydaar[player].dr_dir[2] = PLAYER_DIR_EAST;
							plydaar[player].dr_dir[3] = -1;
							if (drvisea(player, playerFieldY, playerFieldX)) {
								plydaar[player].dr_field[2].y = playerFieldY;
								plydaar[player].dr_field[2].x = playerFieldX + 2;
								plydaar[player].dr_field[3].y = 0;
								return (YES);
							}
							do {
								drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
								if (canEast == 0) {
									playerFieldX = plydaar[player].dr_field[1].x;
									break;
								}
								playerFieldX += 2;
								if (playerFieldX > MAZE_MAX_SIZE-1) {
									playerFieldX = plydaar[player].dr_field[1].x;
									break;
								}
								drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
								if (canNorth == 0 && canSouth == 0 && canEast == 0) {	/* dead end? */
									playerFieldX = plydaar[player].dr_field[1].x;
									break;
								} else if (canEast == 0 && targetFieldY < playerFieldY && canNorth == 0) {
									playerFieldX = plydaar[player].dr_field[1].x;
									break;
								} else if (canEast == 0 && targetFieldY > playerFieldY && canSouth == 0) {
									playerFieldX = plydaar[player].dr_field[1].x;
									break;
								}
								if (canNorth || canSouth) {
									plydaar[player].dr_field[2].y = playerFieldY;
									plydaar[player].dr_field[2].x = playerFieldX;
									plydaar[player].dr_field[3].y = 0;
									if (targetFieldY < playerFieldY && canNorth) {
										plydaar[player].dr_dir[3] = PLAYER_DIR_NORTH+256;
										plydaar[player].dr_dir[4] = -1;
										do {
											drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
											if (canNorth == 0) {
												playerFieldY = plydaar[player].dr_field[2].y;
												break;
											}
											playerFieldY -= 2;
											if (playerFieldY <= 0)
												break;
											drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
											if (drvisno(player, playerFieldY, playerFieldX)) {
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[4].y = 0;
												return (YES);
											}
											if (canWest == 0 && canNorth == 0 && canEast == 0) {	/* dead end? */
												playerFieldY = plydaar[player].dr_field[2].y;
												break;
											} else if (targetFieldX < playerFieldX && canWest) {
												plydaar[player].dr_dir[4] = PLAYER_DIR_WEST;
												plydaar[player].dr_dir[5] = -1;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[4].y = 0;
												return (YES);
											} else if (targetFieldX > playerFieldX && canEast) {
												plydaar[player].dr_dir[4] = PLAYER_DIR_EAST;
												plydaar[player].dr_dir[5] = -1;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[4].y = 0;
												return (YES);
											}
										} while (canNorth);
									} else if (targetFieldY > playerFieldY && canSouth) {
										plydaar[player].dr_dir[3] = PLAYER_DIR_SOUTH;
										plydaar[player].dr_dir[4] = -1;
										do {
											drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
											if (canSouth == 0) {
												playerFieldY = plydaar[player].dr_field[2].y;
												break;
											}
											playerFieldY += 2;
											if (playerFieldY > MAZE_MAX_SIZE-1)
												break;
											drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
											if (drvisso(player, playerFieldY, playerFieldX)) {
												plydaar[player].dr_field[4].y = playerFieldY;
												plydaar[player].dr_field[4].x = playerFieldX;
												plydaar[player].dr_field[5].y = 0;
												return (YES);
											}
											if (canEast == 0 && canWest == 0 && canSouth == 0) {	/* dead end? */
												playerFieldY = plydaar[player].dr_field[2].x;
												break;
											} else if (targetFieldX < playerFieldX && canWest) {
												plydaar[player].dr_dir[4] = PLAYER_DIR_WEST;
												plydaar[player].dr_dir[5] = -1;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[4].y = 0;
												return (YES);
											} else if (targetFieldX > playerFieldX && canEast) {
												plydaar[player].dr_dir[4] = PLAYER_DIR_EAST;
												plydaar[player].dr_dir[5] = -1;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[4].y = 0;
												return (YES);
											}
										} while (canSouth);
									}
								}
							} while (canEast);
							plydaar[player].dr_dir[0] = 0;
							plydaar[player].dr_fieldIndex = 0;
							break;
						}
					} while (canNorth);
					plydaar[player].dr_dir[0] = 0;
					plydaar[player].dr_fieldIndex = 0;
					break;
				}
			} while (canWest);
			plydaar[player].dr_dir[0] = 0;
			plydaar[player].dr_fieldIndex = 0;
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 0, 0, 0);
			playerFieldY = (plydaar[player].ply_y >> MAZE_FIELD_SHIFT) | 1;
			playerFieldX = (plydaar[player].ply_x >> MAZE_FIELD_SHIFT) | 1;
		}
		if (canEast) {
			plydaar[player].dr_dir[0] = PLAYER_DIR_EAST;
			do {
				drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
				if (canEast == 0)
					break;
				playerFieldX += 2;
				if (playerFieldX > MAZE_MAX_SIZE-1)
					break;
				drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
				if (canNorth == 0 && canEast == 0 && canSouth == 0)
					break;
				if (canNorth) {
					plydaar[player].dr_field[0].y = playerFieldY;
					plydaar[player].dr_field[0].x = playerFieldX;
					plydaar[player].dr_dir[1] = PLAYER_DIR_NORTH+256;
					do {
						drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
						if (canNorth == 0) {
							playerFieldY = plydaar[player].dr_field[0].y;
							break;
						}
						playerFieldY -= 2;
						if (playerFieldY <= 0) {
							playerFieldY = plydaar[player].dr_field[0].y;
							break;
						}
						drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
						if (canWest == 0 && canNorth == 0 && canEast == 0) {	/* dead end? */
							playerFieldY = plydaar[player].dr_field[0].y;
							break;
						} else if (canNorth) {
							if (drvisno(player, playerFieldY, playerFieldX)) {
								plydaar[player].dr_field[1].y = playerFieldY;
								plydaar[player].dr_field[1].x = playerFieldX;
								plydaar[player].dr_field[2].y = 0;
								plydaar[player].dr_dir[2] = -1;
								return (YES);
							}
						}
						if (canWest) {
							plydaar[player].dr_field[1].y = playerFieldY;
							plydaar[player].dr_field[1].x = playerFieldX;
							plydaar[player].dr_field[2].y = 0;
							plydaar[player].dr_dir[2] = PLAYER_DIR_WEST;
							plydaar[player].dr_dir[3] = -1;
							if (drviswe(player, playerFieldY, playerFieldX)) {
								plydaar[player].dr_field[2].y = playerFieldY;
								plydaar[player].dr_field[2].x = playerFieldX - 2;
								plydaar[player].dr_field[3].y = 0;
								return (YES);
							}
							do {
								drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
								if (canWest == 0) {
									playerFieldX = plydaar[player].dr_field[1].x;
									break;
								}
								playerFieldX -= 2;
								if (playerFieldX <= 0) {
									playerFieldX = plydaar[player].dr_field[1].x;
									break;
								}
								drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
								if (canSouth == 0 && canNorth == 0 && canWest == 0) {	/* dead end? */
									playerFieldX = plydaar[player].dr_field[1].x;
									break;
								} else if (canNorth == 0 && targetFieldX < playerFieldX && canWest == 0) {
									playerFieldX = plydaar[player].dr_field[1].x;
									break;
								} else if (canSouth == 0 && targetFieldX > playerFieldX && canWest == 0) {
									playerFieldX = plydaar[player].dr_field[1].x;
									break;
								}
								if (canNorth || canSouth) {
									plydaar[player].dr_field[2].y = playerFieldY;
									plydaar[player].dr_field[2].x = playerFieldX;
									plydaar[player].dr_field[3].y = 0;
									if (targetFieldY < playerFieldY && canNorth) {
										plydaar[player].dr_dir[3] = PLAYER_DIR_NORTH+256;
										plydaar[player].dr_dir[4] = -1;
										do {
											drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
											if (canNorth == 0) {
												playerFieldY = plydaar[player].dr_field[2].y;
												break;
											}
											playerFieldY -= 2;
											if (playerFieldY <= 0) {
												playerFieldY = plydaar[player].dr_field[2].y;
												break;
											}
											drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
											if (drvisno(player, playerFieldY, playerFieldX)) {
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[4].y = 0;
												return (YES);
											}
											if (canEast == 0 && canNorth == 0 && canWest == 0) {	/* dead end? */
												playerFieldY = plydaar[player].dr_field[2].y;
												break;
											} else if (targetFieldX < playerFieldX && canWest) {
												plydaar[player].dr_dir[4] = PLAYER_DIR_WEST;
												plydaar[player].dr_dir[5] = -1;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[4].y = 0;
												return (YES);
											} else if (targetFieldX > playerFieldX && canEast) {
												plydaar[player].dr_dir[4] = PLAYER_DIR_EAST;
												plydaar[player].dr_dir[5] = -1;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[4].y = 0;
												return (YES);
											}
										} while (canNorth);
									} else if (targetFieldY > playerFieldY && canSouth) {
										plydaar[player].dr_dir[3] = PLAYER_DIR_SOUTH;
										plydaar[player].dr_dir[4] = -1;
										do {
											drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
											if (canSouth == 0) {
												playerFieldY = plydaar[player].dr_field[2].y;
												break;
											}
											playerFieldY += 2;
											if (playerFieldY > MAZE_MAX_SIZE-1) {
												playerFieldY = plydaar[player].dr_field[2].y;
												break;
											}
											drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
											if (drvisso(player, playerFieldY, playerFieldX)) {
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[4].y = 0;
												return (YES);
											}
											if (canEast == 0 && canWest == 0 && canSouth == 0) {	/* dead end? */
												playerFieldY = plydaar[player].dr_field[2].y;
												break;
											} else if (targetFieldX < playerFieldX && canWest) {
												plydaar[player].dr_dir[4] = PLAYER_DIR_WEST;
												plydaar[player].dr_dir[5] = -1;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[4].y = 0;
												return (YES);
											} else if (targetFieldX > playerFieldX && canEast) {
												plydaar[player].dr_dir[4] = PLAYER_DIR_EAST;
												plydaar[player].dr_dir[5] = -1;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[4].y = 0;
												return (YES);
											}
										} while (canSouth);
									}
								}
							} while (canEast);
							plydaar[player].dr_dir[0] = 0;
							plydaar[player].dr_fieldIndex = 0;
							break;
						}
					} while (canNorth);
					plydaar[player].dr_dir[0] = 0;
					plydaar[player].dr_fieldIndex = 0;
					return (NO);
				}
			} while (canWest);
		}
		plydaar[player].dr_dir[0] = 0;
		plydaar[player].dr_fieldIndex = 0;
		return (NO);
	} else if (wantedDirChar == 's') {
		if (canWest) {
			plydaar[player].dr_dir[0] = PLAYER_DIR_WEST;
			do {
				drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
				if (canWest == 0)
					break;
				playerFieldX -= 2;
				if (playerFieldX <= 0) {
					playerFieldX = (plydaar[player].ply_x >> MAZE_FIELD_SHIFT) | 1;	/* reset the position and exit */
					break;
				}
				drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
				if (canSouth == 0 && canNorth == 0 && canWest == 0) {	/* dead end? */
					playerFieldX = (plydaar[player].ply_x >> MAZE_FIELD_SHIFT) | 1;	/* reset the position and exit */
					break;
				}
				if (canSouth) {
					plydaar[player].dr_field[0].y = playerFieldY;
					plydaar[player].dr_field[0].x = playerFieldX;
					plydaar[player].dr_dir[1] = PLAYER_DIR_SOUTH;
					do {
						drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
						if (canSouth == 0) {
							playerFieldY = plydaar[player].dr_field[0].y;
							break;
						}
						playerFieldY += 2;
						if (playerFieldY > MAZE_MAX_SIZE-1) {
							playerFieldY = plydaar[player].dr_field[0].y;
							break;
						}
						drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
						if (canWest == 0 && canSouth == 0 && canEast == 0) {	/* dead end? */
							playerFieldY = plydaar[player].dr_field[0].y;
							break;
						} else if (canSouth) {
							if (drvisso(player, playerFieldY, playerFieldX)) {
								plydaar[player].dr_field[1].y = playerFieldY;
								plydaar[player].dr_field[1].x = playerFieldX;
								plydaar[player].dr_field[2].y = 0;
								plydaar[player].dr_dir[2] = -1;
								return (YES);
							}
						}
						if (canEast) {
							plydaar[player].dr_field[1].y = playerFieldY;
							plydaar[player].dr_field[1].x = playerFieldX;
							plydaar[player].dr_field[2].y = 0;
							plydaar[player].dr_dir[2] = PLAYER_DIR_EAST;
							plydaar[player].dr_dir[3] = -1;
							if (drvisea(player, playerFieldY, playerFieldX)) {
								plydaar[player].dr_field[2].y = playerFieldY;
								plydaar[player].dr_field[2].x = playerFieldX + 2;
								plydaar[player].dr_field[3].y = 0;
								return (YES);
							}
							do {
								drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
								if (canEast == 0) {
									playerFieldX = plydaar[player].dr_field[1].x;
									break;
								}
								playerFieldX += 2;
								if (playerFieldX > MAZE_MAX_SIZE-1) {
									playerFieldX = plydaar[player].dr_field[1].x;
									break;
								}
								drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
								if (canNorth == 0 && canSouth == 0 && canEast == 0) {	/* dead end? */
									playerFieldX = plydaar[player].dr_field[1].x;
									break;
								} else if (canEast == 0 && targetFieldY < playerFieldY && canNorth == 0) {
									playerFieldX = plydaar[player].dr_field[1].x;
									break;
								} else if (canEast == 0 && targetFieldY > playerFieldY && canSouth == 0) {
									playerFieldX = plydaar[player].dr_field[1].x;
									break;
								}
								if (canNorth || canSouth) {
									plydaar[player].dr_field[2].y = playerFieldY;
									plydaar[player].dr_field[2].x = playerFieldX;
									plydaar[player].dr_field[3].y = 0;
									if (targetFieldY < playerFieldY && canNorth) {
										plydaar[player].dr_dir[3] = PLAYER_DIR_NORTH+256;
										plydaar[player].dr_dir[4] = -1;
										do {
											drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
											if (canNorth == 0) {
												playerFieldY = plydaar[player].dr_field[2].y;
												break;
											}
											playerFieldY -= 2;
											if (playerFieldY < 0) {
												playerFieldY = plydaar[player].dr_field[2].y;
												break;
											}
											drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
											if (drvisno(player, playerFieldY, playerFieldX)) {
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[4].y = 0;
												return (YES);
											}
											if (canWest == 0 && canNorth == 0 && canEast == 0) {	/* dead end? */
												playerFieldY = plydaar[player].dr_field[2].y;
												break;
											} else if (targetFieldX < playerFieldX && canWest) {
												plydaar[player].dr_dir[4] = PLAYER_DIR_WEST;
												plydaar[player].dr_dir[5] = -1;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[4].y = 0;
											} else if (targetFieldX > playerFieldX && canEast) {
												plydaar[player].dr_dir[4] = PLAYER_DIR_EAST;
												plydaar[player].dr_dir[5] = -1;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[4].y = 0;
												return (YES);
											}
										} while (canNorth);
									} else if (targetFieldY > playerFieldY && canSouth) {
										plydaar[player].dr_dir[3] = PLAYER_DIR_SOUTH;
										plydaar[player].dr_dir[4] = -1;
										do {
											drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
											if (canSouth == 0) {
												playerFieldY = plydaar[player].dr_field[2].y;
												break;
											}
											playerFieldY += 2;
											if (playerFieldY > MAZE_MAX_SIZE-1) {
												playerFieldY = plydaar[player].dr_field[2].y;
												break;
											}
											drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
											if (drvisso(player, playerFieldY, playerFieldX)) {
												plydaar[player].dr_field[4].y = playerFieldY;
												plydaar[player].dr_field[4].x = playerFieldX;
												plydaar[player].dr_field[5].y = 0;
												return (YES);
											}
											if (canEast == 0 && canWest == 0 && canSouth == 0) {	/* dead end? */
												playerFieldY = plydaar[player].dr_field[2].x;
												break;
											} else if (targetFieldX < playerFieldX && canWest) {
												plydaar[player].dr_dir[4] = PLAYER_DIR_WEST;
												plydaar[player].dr_dir[5] = -1;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[4].y = 0;
												return (YES);
											} else if (targetFieldX > playerFieldX && canEast) {
												plydaar[player].dr_dir[4] = PLAYER_DIR_EAST;
												plydaar[player].dr_dir[5] = -1;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[4].y = 0;
												return (YES);
											}
										} while (canSouth);
									}
								}
							} while (canEast);
							plydaar[player].dr_dir[0] = 0;
							plydaar[player].dr_fieldIndex = 0;
							break;
						}
					} while (canSouth);
					plydaar[player].dr_dir[0] = 0;
					plydaar[player].dr_fieldIndex = 0;
					break;
				}
			} while (canWest);
			plydaar[player].dr_dir[0] = 0;
			plydaar[player].dr_fieldIndex = 0;
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 0, 0, 0);
			playerFieldY = (plydaar[player].ply_y >> MAZE_FIELD_SHIFT) | 1;
			playerFieldX = (plydaar[player].ply_x >> MAZE_FIELD_SHIFT) | 1;
		}
		if (canEast) {
			plydaar[player].dr_dir[0] = PLAYER_DIR_EAST;
			do {
				drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
				if (canEast == 0)
					break;
				playerFieldX += 2;
				if (playerFieldX > MAZE_MAX_SIZE-1)
					break;
				drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
				if (canNorth == 0 && canEast == 0 && canSouth == 0)
					break;
				if (canSouth) {
					plydaar[player].dr_field[0].y = playerFieldY;
					plydaar[player].dr_field[0].x = playerFieldX;
					plydaar[player].dr_dir[1] = PLAYER_DIR_SOUTH;
					do {
						drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
						if (canSouth == 0) {
							playerFieldY = plydaar[player].dr_field[0].y;
							break;
						}
						playerFieldY += 2;
						if (playerFieldY > MAZE_MAX_SIZE-1) {
							playerFieldY = plydaar[player].dr_field[0].y;
							break;
						}
						drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
						if (canWest == 0 && canSouth == 0 && canEast == 0) {	/* dead end? */
							playerFieldY = plydaar[player].dr_field[0].y;
							break;
						} else if (canSouth) {
							if (drvisso(player, playerFieldY, playerFieldX)) {
								plydaar[player].dr_field[1].y = playerFieldY;
								plydaar[player].dr_field[1].x = playerFieldX;
								plydaar[player].dr_field[2].y = 0;
								plydaar[player].dr_dir[2] = -1;
								return (YES);
							}
						}
						if (canWest) {
							plydaar[player].dr_field[1].y = playerFieldY;
							plydaar[player].dr_field[1].x = playerFieldX;
							plydaar[player].dr_field[2].y = 0;
							plydaar[player].dr_dir[2] = PLAYER_DIR_WEST;
							plydaar[player].dr_dir[3] = -1;
							if (drviswe(player, playerFieldY, playerFieldX)) {
								plydaar[player].dr_field[2].y = playerFieldY;
								plydaar[player].dr_field[2].x = playerFieldX - 2;
								plydaar[player].dr_field[3].y = 0;
								return (YES);
							}
							do {
								drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
								if (canWest == 0) {
									playerFieldX = plydaar[player].dr_field[1].x;
									break;
								}
								playerFieldX -= 2;
								if (playerFieldX <= 0) {
									playerFieldX = plydaar[player].dr_field[1].x;
									break;
								}
								drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
								if (canSouth == 0 && canNorth == 0 && canWest == 0) {	/* dead end? */
									playerFieldX = plydaar[player].dr_field[1].x;
									break;
								} else if (canNorth == 0 && targetFieldX < playerFieldX && canWest == 0) {
									playerFieldX = plydaar[player].dr_field[1].x;
									break;
								} else if (canSouth == 0 && targetFieldX > playerFieldX && canWest == 0) {
									playerFieldX = plydaar[player].dr_field[1].x;
									break;
								}
								if (canNorth || canSouth) {
									plydaar[player].dr_field[2].y = playerFieldY;
									plydaar[player].dr_field[2].x = playerFieldX;
									plydaar[player].dr_field[3].y = 0;
									if (targetFieldY < playerFieldY && canNorth) {
										plydaar[player].dr_dir[3] = PLAYER_DIR_NORTH+256;
										plydaar[player].dr_dir[4] = -1;
										do {
											drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
											if (canNorth == 0) {
												playerFieldY = plydaar[player].dr_field[2].y;
												break;
											}
											playerFieldY -= 2;
											if (playerFieldY <= 0) {
												playerFieldY = plydaar[player].dr_field[2].y;
												break;
											}
											drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
											if (drvisno(player, playerFieldY, playerFieldX)) {
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[4].y = 0;
												return (YES);
											}
											if (canEast == 0 && canNorth == 0 && canWest == 0) {	/* dead end? */
												playerFieldY = plydaar[player].dr_field[2].y;
												break;
											} else if (targetFieldX < playerFieldX && canWest) {
												plydaar[player].dr_dir[4] = PLAYER_DIR_WEST;
												plydaar[player].dr_dir[5] = -1;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[4].y = 0;
												return (YES);
											} else if (targetFieldX > playerFieldX && canEast) {
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[4].y = 0;
												plydaar[player].dr_dir[3] = PLAYER_DIR_EAST;
												plydaar[player].dr_dir[4] = -1;
												return (YES);
											}
										} while (canNorth);
									} else if (targetFieldY > playerFieldY && canSouth) {
										plydaar[player].dr_dir[3] = PLAYER_DIR_SOUTH;
										plydaar[player].dr_dir[4] = -1;
										do {
											drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
											if (canSouth == 0) {
												playerFieldY = plydaar[player].dr_field[2].y;
												break;
											}
											playerFieldY += 2;
											if (playerFieldY > MAZE_MAX_SIZE-1) {
												playerFieldY = plydaar[player].dr_field[2].y;
												break;
											}
											drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
											if (drvisso(player, playerFieldY, playerFieldX)) {
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[4].y = 0;
												return (YES);
											}
											if (canEast == 0 && canWest == 0 && canSouth == 0) {	/* dead end? */
												playerFieldY = plydaar[player].dr_field[2].y;
												break;
											} else if (targetFieldX < playerFieldX && canWest) {
												plydaar[player].dr_dir[4] = PLAYER_DIR_WEST;
												plydaar[player].dr_dir[5] = -1;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[4].y = 0;
												return (YES);
											} else if (targetFieldX > playerFieldX && canEast) {
												plydaar[player].dr_dir[4] = PLAYER_DIR_EAST;
												plydaar[player].dr_dir[5] = -1;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[4].y = 0;
												return (YES);
											}
										} while (canSouth);
									}
								}
							} while (canEast);
							plydaar[player].dr_dir[0] = 0;
							plydaar[player].dr_fieldIndex = 0;
							break;
						}
					} while (canSouth);
					plydaar[player].dr_dir[0] = 0;
					plydaar[player].dr_fieldIndex = 0;
					return (NO);
				}
			} while (canWest);
		}
		plydaar[player].dr_dir[0] = 0;
		plydaar[player].dr_fieldIndex = 0;
		return (NO);
	} else if (wantedDirChar == 'w') {
		if (canSouth) {
			plydaar[player].dr_dir[0] = PLAYER_DIR_SOUTH;
			do {
				drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
				if (canSouth == 0)
					break;
				playerFieldY += 2;
				if (playerFieldY > MAZE_MAX_SIZE-1) {
					playerFieldY = (plydaar[player].ply_y >> MAZE_FIELD_SHIFT) | 1;	/* reset the position and exit */
					break;
				}
				drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
				if (canSouth == 0 && canEast == 0 && canWest == 0) {	/* dead end? */
					playerFieldY = (plydaar[player].ply_y >> MAZE_FIELD_SHIFT) | 1;	/* reset the position and exit */
					break;
				}
				if (canWest) {
					plydaar[player].dr_field[0].y = playerFieldY;
					plydaar[player].dr_field[0].x = playerFieldX;
					plydaar[player].dr_dir[1] = PLAYER_DIR_WEST;
					do {
						drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
						if (canWest == 0) {
							playerFieldX = plydaar[player].dr_field[0].x;
							break;
						}
						playerFieldX -= 2;
						if (playerFieldX <= 0) {
							playerFieldX = plydaar[player].dr_field[0].x;
							break;
						}
						drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
						if (canWest == 0 && canNorth == 0 && canSouth == 0) {	/* dead end? */
							playerFieldX = plydaar[player].dr_field[0].x;
							break;
						} else if (canWest) {
							if (drviswe(player, playerFieldY, playerFieldX)) {
								plydaar[player].dr_field[1].y = playerFieldY;
								plydaar[player].dr_field[1].x = playerFieldX;
								plydaar[player].dr_field[2].y = 0;
								plydaar[player].dr_dir[2] = -1;
								return (YES);
							}
						}
						if (canNorth) {
							plydaar[player].dr_field[1].y = playerFieldY;
							plydaar[player].dr_field[1].x = playerFieldX;
							plydaar[player].dr_field[2].y = 0;
							plydaar[player].dr_dir[2] = PLAYER_DIR_NORTH+256;
							plydaar[player].dr_dir[3] = -1;
							if (drvisno(player, playerFieldY, playerFieldX)) {
								plydaar[player].dr_field[2].y = playerFieldY - 2;
								plydaar[player].dr_field[2].x = playerFieldX;
								plydaar[player].dr_field[3].y = 0;
								return (YES);
							}
							do {
								drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
								if (canNorth == 0) {
									playerFieldY = plydaar[player].dr_field[1].y;
									break;
								}
								playerFieldY -= 2;
								if (playerFieldY < 0) {
									playerFieldY = plydaar[player].dr_field[0].y;
									break;
								}
								drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
								if (canNorth == 0 && canWest == 0 && canEast == 0) {	/* dead end? */
									playerFieldY = plydaar[player].dr_field[1].y;
									break;
								} else if (canNorth == 0 && targetFieldX < playerFieldX && canWest == 0) {
									playerFieldY = plydaar[player].dr_field[1].y;
									break;
								} else if (canNorth == 0 && targetFieldX > playerFieldX && canEast == 0) {
									playerFieldY = plydaar[player].dr_field[1].y;
									break;
								}
								if (canWest || canEast) {
									plydaar[player].dr_field[2].y = playerFieldY;
									plydaar[player].dr_field[2].x = playerFieldX;
									plydaar[player].dr_field[3].y = 0;
									if (targetFieldX < playerFieldX && canWest) {
										plydaar[player].dr_dir[3] = PLAYER_DIR_WEST;
										plydaar[player].dr_dir[4] = -1;
										do {
											drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
											if (canWest == 0) {
												playerFieldX = plydaar[player].dr_field[2].x;
												break;
											}
											playerFieldX -= 2;
											if (playerFieldX <= 0) {
												playerFieldX = plydaar[player].dr_field[2].x;
												break;
											}
											drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
											if (drviswe(player, playerFieldY, playerFieldX)) {
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[4].y = 0;
												return (YES);
											}
											if (canWest == 0 && canNorth == 0 && canSouth == 0) {	/* dead end? */
												playerFieldX = plydaar[player].dr_field[2].x;
												break;
											} else if (targetFieldY < playerFieldY && canNorth) {
												plydaar[player].dr_dir[4] = PLAYER_DIR_NORTH+256;
												plydaar[player].dr_dir[5] = -1;
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[4].y = 0;
												return (YES);
											} else if (targetFieldY > playerFieldY && canSouth) {
												plydaar[player].dr_dir[4] = PLAYER_DIR_SOUTH;
												plydaar[player].dr_dir[5] = -1;
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[4].y = 0;
												return (YES);
											}
										} while (canWest);
									} else if (targetFieldX > playerFieldX && canEast) {
										plydaar[player].dr_dir[3] = PLAYER_DIR_EAST;
										plydaar[player].dr_dir[4] = -1;
										do {
											drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
											if (canEast == 0) {
												playerFieldX = plydaar[player].dr_field[2].x;
												break;
											}
											playerFieldX += 2;
											if (playerFieldX > MAZE_MAX_SIZE-1) {
												playerFieldX = plydaar[player].dr_field[2].x;
												break;
											}
											drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
											if (drvisea(player, playerFieldY, playerFieldX)) {
												plydaar[player].dr_field[4].y = playerFieldY;
												plydaar[player].dr_field[4].x = playerFieldX;
												plydaar[player].dr_field[5].y = 0;
												return (YES);
											}
											if (canEast == 0 && canNorth == 0 && canSouth == 0) {	/* dead end? */
												playerFieldX = plydaar[player].dr_field[2].x;
												break;
											} else if (targetFieldY < playerFieldY && canNorth) {
												plydaar[player].dr_dir[4] = PLAYER_DIR_NORTH+256;
												plydaar[player].dr_dir[5] = -1;
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[4].y = 0;
												return (YES);
											} else if (targetFieldY > playerFieldY && canSouth) {
												plydaar[player].dr_dir[4] = PLAYER_DIR_SOUTH;
												plydaar[player].dr_dir[5] = -1;
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[4].y = 0;
												return (YES);
											}
										} while (canEast);
									}
								}
							} while (canNorth);
							plydaar[player].dr_dir[0] = 0;
							plydaar[player].dr_fieldIndex = 0;
							break;
						}
					} while (canWest);
					plydaar[player].dr_dir[0] = 0;
					plydaar[player].dr_fieldIndex = 0;
					break;
				}
			} while (canSouth);
			plydaar[player].dr_dir[0] = 0;
			plydaar[player].dr_fieldIndex = 0;
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 0, 0, 0);
			playerFieldY = (plydaar[player].ply_y >> MAZE_FIELD_SHIFT) | 1;
			playerFieldX = (plydaar[player].ply_x >> MAZE_FIELD_SHIFT) | 1;
		}
		if (canNorth) {
			plydaar[player].dr_dir[0] = PLAYER_DIR_NORTH+256;
			do {
				drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
				if (canNorth == 0)
					break;
				playerFieldY -= 2;
				if (playerFieldY < 0)
					break;
				drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
				if (canNorth == 0 && canEast == 0 && canWest == 0)
					break;
				if (canWest) {
					plydaar[player].dr_field[0].y = playerFieldY;
					plydaar[player].dr_field[0].x = playerFieldX;
					plydaar[player].dr_dir[1] = PLAYER_DIR_WEST;
					plydaar[player].dr_dir[2] = -1;
					do {
						drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
						if (canWest == 0) {
							playerFieldX = plydaar[player].dr_field[0].x;
							break;
						}
						playerFieldX -= 2;
						if (playerFieldX <= 0) {
							playerFieldX = plydaar[player].dr_field[0].x;
							break;
						}
						drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
						if (canWest == 0 && canNorth == 0 && canSouth == 0) {	/* dead end? */
							playerFieldX = plydaar[player].dr_field[0].x;
							break;
						} else if (canWest) {
							if (drviswe(player, playerFieldY, playerFieldX)) {
								plydaar[player].dr_field[1].y = playerFieldY;
								plydaar[player].dr_field[1].x = playerFieldX;
								plydaar[player].dr_field[2].y = 0;
								plydaar[player].dr_dir[2] = -1;
								return (YES);
							}
						}
						if (canSouth) {
							plydaar[player].dr_field[1].y = playerFieldY;
							plydaar[player].dr_field[1].x = playerFieldX;
							plydaar[player].dr_field[2].y = 0;
							plydaar[player].dr_dir[2] = PLAYER_DIR_SOUTH;
							plydaar[player].dr_dir[3] = -1;
							if (drvisso(player, playerFieldY, playerFieldX)) {
								plydaar[player].dr_field[2].y = playerFieldY + 2;
								plydaar[player].dr_field[2].x = playerFieldX;
								plydaar[player].dr_field[3].y = 0;
								return (YES);
							}
							do {
								drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
								if (canSouth == 0) {
									playerFieldY = plydaar[player].dr_field[0].y;
									break;
								}
								playerFieldY += 2;
								if (playerFieldY > MAZE_MAX_SIZE-1) {
									playerFieldY = plydaar[player].dr_field[0].y;
									break;
								}
								drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
								if (canSouth == 0 && canEast == 0 && canWest == 0) {	/* dead end? */
									playerFieldY = plydaar[player].dr_field[1].y;
									break;
								} else if (canSouth == 0 && targetFieldX < playerFieldX && canWest == 0) {
									playerFieldY = plydaar[player].dr_field[1].y;
									break;
								} else if (canSouth == 0 && targetFieldX > playerFieldX && canEast == 0) {
									playerFieldY = plydaar[player].dr_field[1].y;
									break;
								}
								if (canWest || canEast) {
									plydaar[player].dr_field[2].y = playerFieldY;
									plydaar[player].dr_field[2].x = playerFieldX;
									plydaar[player].dr_field[3].y = 0;
									if (targetFieldX < playerFieldX && canWest) {
										plydaar[player].dr_dir[3] = PLAYER_DIR_WEST;
										plydaar[player].dr_dir[4] = -1;
										do {
											drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
											if (canWest == 0) {
												playerFieldX = plydaar[player].dr_field[2].x;
												break;
											}
											playerFieldX -= 2;
											if (playerFieldX <= 0) {
												playerFieldX = plydaar[player].dr_field[2].x;
												break;
											}
											drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
											if (drviswe(player, playerFieldY, playerFieldX)) {
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[4].y = 0;
												return (YES);
											}
											if (canWest == 0 && canNorth == 0 && canSouth == 0) {	/* dead end? */
												playerFieldX = plydaar[player].dr_field[2].x;
												break;
											} else if (targetFieldY < playerFieldY && canNorth) {
												plydaar[player].dr_dir[4] = PLAYER_DIR_NORTH+256;
												plydaar[player].dr_dir[5] = -1;
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[4].y = 0;
												return (YES);
											} else if (targetFieldY > playerFieldY && canSouth) {
												plydaar[player].dr_dir[4] = PLAYER_DIR_SOUTH;
												plydaar[player].dr_dir[5] = -1;
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[4].y = 0;
												return (YES);
											}
										} while (canWest);
									} else if (targetFieldX > playerFieldX && canEast) {
										plydaar[player].dr_dir[3] = PLAYER_DIR_EAST;
										plydaar[player].dr_dir[4] = -1;
										do {
											drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
											if (canEast == 0) {
												playerFieldX = plydaar[player].dr_field[2].x;
												break;
											}
											playerFieldX += 2;
											if (playerFieldX > MAZE_MAX_SIZE-1) {
												playerFieldX = plydaar[player].dr_field[2].x;
												break;
											}
											drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
											if (drvisea(player, playerFieldY, playerFieldX)) {
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[4].y = 0;
												return (YES);
											}
											if (canEast == 0 && canNorth == 0 && canSouth == 0) {	/* dead end? */
												playerFieldX = plydaar[player].dr_field[2].x;
												break;
											} else if (targetFieldY < playerFieldY && canNorth) {
												plydaar[player].dr_dir[4] = PLAYER_DIR_NORTH+256;
												plydaar[player].dr_dir[5] = -1;
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[4].y = 0;
												return (YES);
											} else if (targetFieldY > playerFieldY && canSouth) {
												plydaar[player].dr_dir[4] = PLAYER_DIR_SOUTH;
												plydaar[player].dr_dir[5] = -1;
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[4].y = 0;
												return (YES);
											}
										} while (canEast);
									}
								}
							} while (canSouth);
							plydaar[player].dr_dir[0] = 0;
							plydaar[player].dr_fieldIndex = 0;
							break;
						}
					} while (canWest);
					plydaar[player].dr_dir[0] = 0;
					plydaar[player].dr_fieldIndex = 0;
					return (NO);
				}
			} while (canNorth);
		}
		plydaar[player].dr_dir[0] = 0;
		plydaar[player].dr_fieldIndex = 0;
		return (NO);
	} else if (wantedDirChar == 'e') {
		if (canSouth) {
			plydaar[player].dr_dir[0] = PLAYER_DIR_SOUTH;
			plydaar[player].dr_dir[1] = -1;
			do {
				drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
				if (canSouth == 0)
					break;
				playerFieldY += 2;
				if (playerFieldY > MAZE_MAX_SIZE-1) {
					playerFieldY = (plydaar[player].ply_y >> MAZE_FIELD_SHIFT) | 1;	/* reset the position and exit */
					break;
				}
				drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
				if (canSouth == 0 && canEast == 0 && canWest == 0) {	/* dead end? */
					playerFieldY = (plydaar[player].ply_y >> MAZE_FIELD_SHIFT) | 1;	/* reset the position and exit */
					break;
				}
				if (canEast) {
					plydaar[player].dr_field[0].y = playerFieldY;
					plydaar[player].dr_field[0].x = playerFieldX;
					plydaar[player].dr_dir[1] = PLAYER_DIR_EAST;
					plydaar[player].dr_dir[2] = -1;
					do {
						drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
						if (canEast == 0) {
							playerFieldX = plydaar[player].dr_field[0].x;
							break;
						}
						playerFieldX += 2;
						if (playerFieldX > MAZE_MAX_SIZE-1) {
							playerFieldX = plydaar[player].dr_field[0].x;
							break;
						}
						drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
						if (canEast == 0 && canNorth == 0 && canSouth == 0) {	/* dead end? */
							playerFieldX = plydaar[player].dr_field[0].x;
							break;
						} else if (canEast) {
							if (drvisea(player, playerFieldY, playerFieldX)) {
								plydaar[player].dr_field[1].y = playerFieldY;
								plydaar[player].dr_field[1].x = playerFieldX;
								plydaar[player].dr_field[2].y = 0;
								plydaar[player].dr_dir[2] = -1;
								return (YES);
							}
						}
						if (canNorth) {
							plydaar[player].dr_field[1].y = playerFieldY;
							plydaar[player].dr_field[1].x = playerFieldX;
							plydaar[player].dr_field[2].y = 0;
							plydaar[player].dr_dir[2] = PLAYER_DIR_NORTH+256;
							plydaar[player].dr_dir[3] = -1;
							if (drvisno(player, playerFieldY, playerFieldX)) {
								plydaar[player].dr_field[2].y = playerFieldY - 2;
								plydaar[player].dr_field[2].x = playerFieldX;
								plydaar[player].dr_field[3].y = 0;
								return (YES);
							}
							do {
								drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
								if (canNorth == 0) {
									playerFieldY = plydaar[player].dr_field[1].y;
									break;
								}
								playerFieldY -= 2;
								if (playerFieldY < 0) {
									playerFieldY = plydaar[player].dr_field[1].y;
									break;
								}
								drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
								if (canNorth == 0 && canWest == 0 && canEast == 0) {	/* dead end? */
									playerFieldY = plydaar[player].dr_field[1].y;
									break;
								} else if (canNorth == 0 && targetFieldX < playerFieldX && canWest == 0) {
									playerFieldY = plydaar[player].dr_field[1].y;
									break;
								} else if (canNorth == 0 && targetFieldX > playerFieldX && canEast == 0) {
									playerFieldY = plydaar[player].dr_field[1].y;
									break;
								}
								if (canWest || canEast) {
									plydaar[player].dr_field[2].y = playerFieldY;
									plydaar[player].dr_field[2].x = playerFieldX;
									plydaar[player].dr_field[3].y = 0;
									if (targetFieldX < playerFieldX && canWest) {
										plydaar[player].dr_dir[3] = PLAYER_DIR_WEST;
										plydaar[player].dr_dir[4] = -1;
										do {
											drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
											if (canWest == 0) {
												playerFieldX = plydaar[player].dr_field[2].x;
												break;
											}
											playerFieldX -= 2;
											if (playerFieldX <= 0) {
												playerFieldX = plydaar[player].dr_field[2].x;
												break;
											}
											drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
											if (drviswe(player, playerFieldY, playerFieldX)) {
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[4].y = 0;
												return (YES);
											}
											if (canWest == 0 && canNorth == 0 && canSouth == 0) {	/* dead end? */
												playerFieldX = plydaar[player].dr_field[2].x;
												break;
											} else if (targetFieldY < playerFieldY && canNorth) {
												plydaar[player].dr_dir[4] = PLAYER_DIR_NORTH+256;
												plydaar[player].dr_dir[5] = -1;
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[4].y = 0;
												return (YES);
											} else if (targetFieldY > playerFieldY && canSouth) {
												plydaar[player].dr_dir[4] = PLAYER_DIR_SOUTH;
												plydaar[player].dr_dir[5] = -1;
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[4].y = 0;
												return (YES);
											}
										} while (canWest);
									} else if (targetFieldX > playerFieldX && canEast) {
										plydaar[player].dr_dir[3] = PLAYER_DIR_EAST;
										plydaar[player].dr_dir[4] = -1;
										do {
											drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
											if (canEast == 0) {
												playerFieldX = plydaar[player].dr_field[2].x;
												break;
											}
											playerFieldX += 2;
											if (playerFieldX > MAZE_MAX_SIZE-1) {
												playerFieldX = plydaar[player].dr_field[2].x;
												break;
											}
											drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
											if (drvisea(player, playerFieldY, playerFieldX)) {
												plydaar[player].dr_field[4].y = playerFieldY;
												plydaar[player].dr_field[4].x = playerFieldX;
												plydaar[player].dr_field[5].y = 0;
												return (YES);
											}
											if (canEast == 0 && canNorth == 0 && canSouth == 0) {	/* dead end? */
												playerFieldX = plydaar[player].dr_field[2].x;
												break;
											} else if (targetFieldY < playerFieldY && canNorth) {
												plydaar[player].dr_dir[4] = PLAYER_DIR_NORTH+256;
												plydaar[player].dr_dir[5] = -1;
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[4].y = 0;
												return (YES);
											} else if (targetFieldY > playerFieldY && canSouth) {
												plydaar[player].dr_dir[4] = PLAYER_DIR_SOUTH;
												plydaar[player].dr_dir[5] = -1;
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[4].y = 0;
												return (YES);
											}
										} while (canEast);
									}
								}
							} while (canNorth);
							plydaar[player].dr_dir[0] = 0;
							plydaar[player].dr_fieldIndex = 0;
							break;
						}
					} while (canEast);
					plydaar[player].dr_dir[0] = 0;
					plydaar[player].dr_fieldIndex = 0;
					break;
				}
			} while (canSouth);
			plydaar[player].dr_dir[0] = 0;
			plydaar[player].dr_fieldIndex = 0;
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 0, 0, 0);
			playerFieldY = (plydaar[player].ply_y >> MAZE_FIELD_SHIFT) | 1;
			playerFieldX = (plydaar[player].ply_x >> MAZE_FIELD_SHIFT) | 1;
		}
		if (canNorth) {
			plydaar[player].dr_dir[0] = PLAYER_DIR_NORTH+256;
			do {
				drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
				if (canNorth == 0)
					break;
				playerFieldY -= 2;
				if (playerFieldY < 0)
					break;
				drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
				if (canEast) {
					plydaar[player].dr_field[0].y = playerFieldY;
					plydaar[player].dr_field[0].x = playerFieldX;
					plydaar[player].dr_dir[1] = PLAYER_DIR_EAST;
					do {
						drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
						if (canEast == 0) {
							playerFieldX = plydaar[player].dr_field[0].x;
							break;
						}
						playerFieldX += 2;
						if (playerFieldX > MAZE_MAX_SIZE-1) {
							playerFieldX = plydaar[player].dr_field[0].x;
							break;
						}
						drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
						if (canEast == 0 && canNorth == 0 && canSouth == 0) {	/* dead end? */
							playerFieldX = plydaar[player].dr_field[0].x;
							break;
						} else if (canEast) {
							if (drvisea(player, playerFieldY, playerFieldX)) {
								plydaar[player].dr_field[1].y = playerFieldY;
								plydaar[player].dr_field[1].x = playerFieldX;
								plydaar[player].dr_field[2].y = 0;
								plydaar[player].dr_dir[2] = -1;
								return (YES);
							}
						}
						if (canSouth) {
							plydaar[player].dr_field[1].y = playerFieldY;
							plydaar[player].dr_field[1].x = playerFieldX;
							plydaar[player].dr_field[2].y = 0;
							plydaar[player].dr_dir[2] = PLAYER_DIR_SOUTH;
							plydaar[player].dr_dir[3] = -1;
							do {
								drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
								if (canSouth == 0) {
									playerFieldY = plydaar[player].dr_field[1].y;
									break;
								}
								playerFieldY += 2;
								if (playerFieldY > MAZE_MAX_SIZE-1) {
									playerFieldY = plydaar[player].dr_field[0].y;
									break;
								}
								drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
								if (canSouth && drvisso(player, playerFieldY, playerFieldX)) {
									plydaar[player].dr_field[2].y = playerFieldY + 2;
									plydaar[player].dr_field[2].x = playerFieldX;
									plydaar[player].dr_field[3].y = 0;
									return (YES);
								} else if (canSouth == 0 && canEast == 0 && canWest == 0) {	/* dead end? */
									playerFieldY = plydaar[player].dr_field[1].y;
									break;
								} else if (canSouth == 0 && targetFieldX < playerFieldX && canWest == 0) {
									playerFieldY = plydaar[player].dr_field[1].y;
									break;
								} else if (canSouth == 0 && targetFieldX > playerFieldX && canEast == 0) {
									playerFieldY = plydaar[player].dr_field[1].y;
									break;
								}
								if (canWest || canEast) {
									plydaar[player].dr_field[2].y = playerFieldY;
									plydaar[player].dr_field[2].x = playerFieldX;
									plydaar[player].dr_field[3].y = 0;
									if (targetFieldX < playerFieldX && canWest) {
										plydaar[player].dr_dir[3] = PLAYER_DIR_WEST;
										plydaar[player].dr_dir[4] = -1;
										do {
											drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
											if (canWest == 0) {
												playerFieldX = plydaar[player].dr_field[2].x;
												break;
											}
											playerFieldX -= 2;
											if (playerFieldX <= 0) {
												playerFieldX = plydaar[player].dr_field[2].x;
												break;
											}
											drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
											if (drviswe(player, playerFieldY, playerFieldX)) {
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[4].y = 0;
												return (YES);
											}
											if (canWest == 0 && canNorth == 0 && canSouth == 0) {	/* dead end? */
												playerFieldX = plydaar[player].dr_field[2].x;
												break;
											} else if (targetFieldY < playerFieldY && canNorth) {
												plydaar[player].dr_dir[4] = PLAYER_DIR_NORTH+256;
												plydaar[player].dr_dir[5] = -1;
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[4].y = 0;
												return (YES);
											} else if (targetFieldY > playerFieldY && canSouth) {
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[4].y = 0;
												plydaar[player].dr_dir[3] = PLAYER_DIR_SOUTH;
												plydaar[player].dr_dir[4] = -1;
												return (YES);
											}
										} while (canWest);
									} else if (targetFieldX > playerFieldX && canEast) {
										plydaar[player].dr_dir[3] = PLAYER_DIR_EAST;
										plydaar[player].dr_dir[4] = -1;
										do {
											drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
											if (canEast == 0) {
												playerFieldX = plydaar[player].dr_field[2].x;
												break;
											}
											playerFieldX += 2;
											if (playerFieldX > MAZE_MAX_SIZE-1) {
												playerFieldX = plydaar[player].dr_field[2].x;
												break;
											}
											drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
											if (drvisea(player, playerFieldY, playerFieldX)) {
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[4].y = 0;
												return (YES);
											}
											if (canEast == 0 && canNorth == 0 && canSouth == 0) {	/* dead end? */
												playerFieldX = plydaar[player].dr_field[2].x;
												break;
											} else if (targetFieldY < playerFieldY && canNorth) {
												plydaar[player].dr_dir[4] = PLAYER_DIR_NORTH+256;
												plydaar[player].dr_dir[5] = -1;
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[4].y = 0;
												return (YES);
											} else if (targetFieldY > playerFieldY && canSouth) {
												plydaar[player].dr_dir[4] = PLAYER_DIR_SOUTH;
												plydaar[player].dr_dir[5] = -1;
												plydaar[player].dr_field[3].y = playerFieldY;
												plydaar[player].dr_field[3].x = playerFieldX;
												plydaar[player].dr_field[4].y = 0;
												return (YES);
											}
										} while (canEast);
									}
								}
							} while (canSouth);
							plydaar[player].dr_dir[0] = 0;
							plydaar[player].dr_fieldIndex = 0;
							break;
						}
					} while (canEast);
					plydaar[player].dr_dir[0] = 0;
					plydaar[player].dr_fieldIndex = 0;
					return (NO);
				}
			} while (canNorth);
		}
		plydaar[player].dr_dir[0] = 0;
		plydaar[player].dr_fieldIndex = 0;
		return (NO);
	} else {
		plydaar[player].dr_dir[0] = 0;
		plydaar[player].dr_fieldIndex = 0;
		return (NO);
	}
}

/* ============ FE350 (game text 0xe350) ============ */
/* drone_sub_ninja_north */
drnnort(player, wantedDirChar)
int player, wantedDirChar;
{
	int canNorth, canSouth, canEast, canWest;
	int playerFieldY, playerFieldX, targetPlayerFieldY, targetPlayerFieldX;
	int unusedField;
	int target_player;

	plydaar[player].dr_fieldIndex = 0;
	plydaar[player].dr_upRotationCounter = 0;
	plydaar[player].dr_rotateCounter = 0;
	plydaar[player].dr_dir[0] = 0;
	plydaar[player].dr_field[0].y = 0;
	target_player = plydaar[player].dr_currentTarget;
	playerFieldY = (plydaar[player].ply_y >> MAZE_FIELD_SHIFT) | 1;
	playerFieldX = (plydaar[player].ply_x >> MAZE_FIELD_SHIFT) | 1;
	targetPlayerFieldY = (plydaar[target_player].ply_y >> MAZE_FIELD_SHIFT) | 1;
	targetPlayerFieldX = (plydaar[target_player].ply_x >> MAZE_FIELD_SHIFT) | 1;
	drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 0, 0, 0);
	if (wantedDirChar == 'e' && canEast == 0 && canNorth == 0 && canWest) {
		do {
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
			if (canWest == 0)
				break;
			playerFieldX -= 2;
			if (playerFieldX <= 0)
				break;
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
			if (canNorth) {
				plydaar[player].dr_field[0].y = playerFieldY;
				plydaar[player].dr_field[0].x = playerFieldX;
				do {
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canNorth == 0) {
						playerFieldY = plydaar[player].dr_field[0].y;
						break;
					}
					playerFieldY -= 2;
					if (playerFieldY <= 0) {
						playerFieldY = plydaar[player].dr_field[0].y;
						break;
					}
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canNorth == 0 && canEast == 0) {
						playerFieldY = plydaar[player].dr_field[0].y;
						break;
					}
					if (canEast) {
						plydaar[player].dr_field[1].y = playerFieldY;
						plydaar[player].dr_field[1].x = playerFieldX;
						do {
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canEast == 0) {
								playerFieldX = plydaar[player].dr_field[1].x;
								break;
							}
							playerFieldX += 2;
							if (playerFieldX > MAZE_MAX_SIZE-1) {
								playerFieldX = plydaar[player].dr_field[1].x;
								break;
							}
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canSouth == 0 && canEast == 0) {
								playerFieldX = plydaar[player].dr_field[1].x;
								break;
							}
							if (canSouth) {
								plydaar[player].dr_field[2].y = playerFieldY;
								plydaar[player].dr_field[2].x = playerFieldX;
								plydaar[player].dr_field[3].y = playerFieldY + 2;
								plydaar[player].dr_field[3].x = playerFieldX;
								plydaar[player].dr_field[4].y = 0;
								plydaar[player].dr_dir[0] = PLAYER_DIR_WEST;
								plydaar[player].dr_dir[1] = PLAYER_DIR_NORTH+256;
								plydaar[player].dr_dir[2] = PLAYER_DIR_EAST;
								plydaar[player].dr_dir[3] = PLAYER_DIR_SOUTH;
								plydaar[player].dr_dir[4] = -1;
								plydaar[player].dr_fieldIndex = 0;
								return(YES);
							}
						} while (canEast);
						plydaar[player].dr_dir[0] = 0;
						plydaar[player].dr_fieldIndex = 0;
						return(NO);
					}
				} while (canNorth);
				plydaar[player].dr_dir[0] = 0;
				plydaar[player].dr_fieldIndex = 0;
				return(NO);
			}
		} while (canWest);
		plydaar[player].dr_dir[0] = 0;
		plydaar[player].dr_fieldIndex = 0;
		return(NO);
	}
	else if (wantedDirChar == 'w' && canWest == 0 && canNorth == 0 && canEast) {
		do {
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
			if (canEast == 0)
				break;
			playerFieldX += 2;
			if (playerFieldX > MAZE_MAX_SIZE-1)
				break;
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
			if (canNorth) {
				plydaar[player].dr_field[0].y = playerFieldY;
				plydaar[player].dr_field[0].x = playerFieldX;
				do {
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canNorth == 0) {
						playerFieldY = plydaar[player].dr_field[0].y;
						break;
					}
					playerFieldY -= 2;
					if (playerFieldY <= 0) {
						playerFieldY = plydaar[player].dr_field[0].y;
						break;
					}
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canNorth == 0 && canWest == 0) {
						playerFieldY = plydaar[player].dr_field[0].y;
						break;
					}
					if (canWest) {
						plydaar[player].dr_field[1].y = playerFieldY;
						plydaar[player].dr_field[1].x = playerFieldX;
						do {
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canWest == 0) {
								playerFieldX = plydaar[player].dr_field[1].x;
								break;
							}
							playerFieldX -= 2;
							if (playerFieldX < 0) {
								playerFieldX = plydaar[player].dr_field[1].x;
								break;
							}
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canWest == 0 && canSouth == 0) {
								playerFieldX = plydaar[player].dr_field[1].x;
								break;
							}
							if (canSouth) {
								plydaar[player].dr_field[2].y = playerFieldY;
								plydaar[player].dr_field[2].x = playerFieldX;
								plydaar[player].dr_field[3].y = playerFieldY + 2;
								plydaar[player].dr_field[3].x = playerFieldX;
								plydaar[player].dr_field[4].y = 0;
								plydaar[player].dr_dir[0] = PLAYER_DIR_EAST;
								plydaar[player].dr_dir[1] = PLAYER_DIR_NORTH+256;
								plydaar[player].dr_dir[2] = PLAYER_DIR_WEST;
								plydaar[player].dr_dir[3] = PLAYER_DIR_SOUTH;
								plydaar[player].dr_dir[4] = -1;
								plydaar[player].dr_fieldIndex = 0;
								return(YES);
							}
						} while (canWest);
						plydaar[player].dr_dir[0] = 0;
						plydaar[player].dr_fieldIndex = 0;
						return(NO);
					}
				} while (canNorth);
				plydaar[player].dr_dir[0] = 0;
				plydaar[player].dr_fieldIndex = 0;
				return(NO);
			}
		} while (canEast);
		plydaar[player].dr_dir[0] = 0;
		plydaar[player].dr_fieldIndex = 0;
		return(NO);
	}
	else if (canNorth) {
		do {
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
			if (canNorth == 0)
				break;
			playerFieldY -= 2;
			if (playerFieldY < 0)
				break;
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
			if (wantedDirChar == 'w' && canWest) {
				plydaar[player].dr_field[0].y = playerFieldY;
				plydaar[player].dr_field[0].x = playerFieldX;
				do {
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canWest == 0) {
						playerFieldX = plydaar[player].dr_field[0].x;
						break;
					}
					playerFieldX -= 2;
					if (playerFieldX <= 0) {
						playerFieldX = plydaar[player].dr_field[0].x;
						break;
					}
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canWest == 0 && canSouth == 0) {
						playerFieldX = plydaar[player].dr_field[0].x;
						break;
					}
					if (canSouth) {
						plydaar[player].dr_field[1].y = playerFieldY;
						plydaar[player].dr_field[1].x = playerFieldX;
						do {
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canSouth == 0) {
								playerFieldY = plydaar[player].dr_field[1].y;
								break;
							}
							playerFieldY += 2;
							if (playerFieldY > MAZE_MAX_SIZE-1) {
								playerFieldY = plydaar[player].dr_field[1].y;
								break;
							}
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canSouth == 0 && canEast == 0 && canWest == 0) {	/* dead end? */
								playerFieldY = plydaar[player].dr_field[1].y;
								break;
							}
							else if (playerFieldX == targetPlayerFieldX || canSouth || canEast || canWest) {
								plydaar[player].dr_field[2].y = playerFieldY;
								plydaar[player].dr_field[2].x = playerFieldX;
								plydaar[player].dr_field[3].y = 0;
								plydaar[player].dr_dir[0] = PLAYER_DIR_NORTH+256;
								plydaar[player].dr_dir[1] = PLAYER_DIR_WEST;
								plydaar[player].dr_dir[2] = PLAYER_DIR_SOUTH;
								plydaar[player].dr_dir[3] = -1;
								plydaar[player].dr_fieldIndex = 0;
								return(YES);
							}
						} while (canSouth);
					}
				} while (canWest);
			}
			else if (wantedDirChar == 'e' && canEast) {
				plydaar[player].dr_field[0].y = playerFieldY;
				plydaar[player].dr_field[0].x = playerFieldX;
				do {
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canEast == 0) {
						playerFieldX = plydaar[player].dr_field[0].x;
						break;
					}
					playerFieldX += 2;
					if (playerFieldX > MAZE_MAX_SIZE-1) {
						playerFieldX = plydaar[player].dr_field[0].x;
						break;
					}
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canEast == 0 && canSouth == 0) {
						playerFieldX = plydaar[player].dr_field[0].x;
						break;
					}
					if (canSouth) {
						plydaar[player].dr_field[1].y = playerFieldY;
						plydaar[player].dr_field[1].x = playerFieldX;
						do {
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canSouth == 0) {
								playerFieldY = plydaar[player].dr_field[1].y;
								break;
							}
							playerFieldY += 2;
							if (playerFieldY > MAZE_MAX_SIZE-1) {
								playerFieldY = plydaar[player].dr_field[1].y;
								break;
							}
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canEast == 0 && canSouth == 0 && canWest == 0) {	/* dead end? */
								playerFieldY = plydaar[player].dr_field[1].y;
								break;
							}
							else if (playerFieldX == targetPlayerFieldX || canSouth || canEast || canWest) {
								plydaar[player].dr_field[2].y = playerFieldY;
								plydaar[player].dr_field[2].x = playerFieldX;
								plydaar[player].dr_field[3].y = 0;
								plydaar[player].dr_dir[0] = PLAYER_DIR_NORTH+256;
								plydaar[player].dr_dir[1] = PLAYER_DIR_EAST;
								plydaar[player].dr_dir[2] = PLAYER_DIR_SOUTH;
								plydaar[player].dr_dir[3] = -1;
								plydaar[player].dr_fieldIndex = 0;
								return(YES);
							}
						} while (canSouth);
					}
				} while (canEast);
			}
		} while (canNorth);
	}
	playerFieldY = (plydaar[player].ply_y >> MAZE_FIELD_SHIFT) | 1;
	playerFieldX = (plydaar[player].ply_x >> MAZE_FIELD_SHIFT) | 1;
	drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 0, 0, 0);
	if (wantedDirChar == 'w' && canNorth) {
		do {
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
			if (canNorth == 0)
				break;
			playerFieldY -= 2;
			if (playerFieldY <= 0)
				break;
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
			if (canEast) {
				plydaar[player].dr_field[0].y = playerFieldY;
				plydaar[player].dr_field[0].x = playerFieldX;
				do {
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canEast == 0) {
						playerFieldX = plydaar[player].dr_field[0].x;
						break;
					}
					playerFieldX += 2;
					if (playerFieldX > MAZE_MAX_SIZE-1) {
						playerFieldX = plydaar[player].dr_field[0].x;
						break;
					}
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canEast == 0 && canNorth == 0) {
						playerFieldX = plydaar[player].dr_field[0].x;
						break;
					}
					if (canNorth) {
						plydaar[player].dr_field[1].y = playerFieldY;
						plydaar[player].dr_field[1].x = playerFieldX;
						do {
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canNorth == 0) {
								playerFieldY = plydaar[player].dr_field[1].y;
								break;
							}
							playerFieldY -= 2;
							if (playerFieldY <= 0) {
								playerFieldY = plydaar[player].dr_field[1].y;
								break;
							}
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canNorth == 0 && canWest == 0) {
								playerFieldY = plydaar[player].dr_field[1].y;
								break;
							}
							if (canWest) {
								plydaar[player].dr_field[2].y = playerFieldY;
								plydaar[player].dr_field[2].x = playerFieldX;
								plydaar[player].dr_field[3].y = playerFieldY;
								plydaar[player].dr_field[3].x = playerFieldX - 2;
								plydaar[player].dr_field[4].y = 0;
								plydaar[player].dr_dir[0] = PLAYER_DIR_NORTH+256;
								plydaar[player].dr_dir[1] = PLAYER_DIR_EAST;
								plydaar[player].dr_dir[2] = PLAYER_DIR_NORTH+256;
								plydaar[player].dr_dir[3] = PLAYER_DIR_WEST;
								plydaar[player].dr_dir[4] = -1;
								plydaar[player].dr_fieldIndex = 0;
								return(YES);
							}
						} while (canNorth);
						plydaar[player].dr_dir[0] = 0;
						plydaar[player].dr_fieldIndex = 0;
						return(NO);
					}
				} while (canEast);
				plydaar[player].dr_dir[0] = 0;
				plydaar[player].dr_fieldIndex = 0;
				return(NO);
			}
		} while (canNorth);
		plydaar[player].dr_dir[0] = 0;
		plydaar[player].dr_fieldIndex = 0;
		return(NO);
	}
	else if (wantedDirChar == 'e' && canNorth) {
		do {
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
			if (canNorth == 0)
				break;
			playerFieldY -= 2;
			if (playerFieldY <= 0) {
				playerFieldY = plydaar[player].dr_field[0].y;
				break;
			}
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
			if (canWest) {
				plydaar[player].dr_field[0].y = playerFieldY;
				plydaar[player].dr_field[0].x = playerFieldX;
				do {
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canWest == 0) {
						playerFieldX = plydaar[player].dr_field[0].x;
						break;
					}
					playerFieldX -= 2;
					if (playerFieldX <= 0) {
						playerFieldX = plydaar[player].dr_field[0].x;
						break;
					}
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canWest == 0 && canNorth == 0) {
						playerFieldX = plydaar[player].dr_field[0].x;
						break;
					}
					if (canNorth) {
						plydaar[player].dr_field[1].y = playerFieldY;
						plydaar[player].dr_field[1].x = playerFieldX;
						do {
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canNorth == 0) {
								playerFieldY = plydaar[player].dr_field[1].y;
								break;
							}
							playerFieldY -= 2;
							if (playerFieldY <= 0) {
								playerFieldY = plydaar[player].dr_field[1].y;
								break;
							}
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canNorth == 0 && canEast == 0) {
								playerFieldY = plydaar[player].dr_field[1].y;
								break;
							}
							if (canEast) {
								plydaar[player].dr_field[2].y = playerFieldY;
								plydaar[player].dr_field[2].x = playerFieldX;
								plydaar[player].dr_field[3].y = playerFieldY;
								plydaar[player].dr_field[3].x = playerFieldX + 2;
								plydaar[player].dr_field[4].y = 0;
								plydaar[player].dr_dir[0] = PLAYER_DIR_NORTH+256;
								plydaar[player].dr_dir[1] = PLAYER_DIR_WEST;
								plydaar[player].dr_dir[2] = PLAYER_DIR_NORTH+256;
								plydaar[player].dr_dir[3] = PLAYER_DIR_EAST;
								plydaar[player].dr_dir[4] = -1;
								plydaar[player].dr_fieldIndex = 0;
								return(YES);
							}
						} while (canNorth);
						plydaar[player].dr_dir[0] = 0;
						plydaar[player].dr_fieldIndex = 0;
						return(NO);
					}
				} while (canWest);
				plydaar[player].dr_dir[0] = 0;
				plydaar[player].dr_fieldIndex = 0;
				return(NO);
			}
		} while (canNorth);
		plydaar[player].dr_dir[0] = 0;
		plydaar[player].dr_fieldIndex = 0;
		return(NO);
	}
	else {
		plydaar[player].dr_dir[0] = 0;
		plydaar[player].dr_fieldIndex = 0;
		return(NO);
	}
}

/* ============ FFC36 (game text 0xfc36) ============ */
/* drone_sub_ninja_south */
drnsout(player, wantedDirChar)
int player, wantedDirChar;
{
	int canNorth, canSouth, canEast, canWest;
	int playerFieldY, playerFieldX, targetPlayerFieldY, targetPlayerFieldX;
	int unusedField;
	int target_player;

	plydaar[player].dr_fieldIndex = 0;
	plydaar[player].dr_upRotationCounter = 0;
	plydaar[player].dr_rotateCounter = 0;
	plydaar[player].dr_dir[0] = 0;
	plydaar[player].dr_field[0].y = 0;
	target_player = plydaar[player].dr_currentTarget;
	playerFieldY = (plydaar[player].ply_y >> MAZE_FIELD_SHIFT) | 1;
	playerFieldX = (plydaar[player].ply_x >> MAZE_FIELD_SHIFT) | 1;
	targetPlayerFieldY = (plydaar[target_player].ply_y >> MAZE_FIELD_SHIFT) | 1;
	targetPlayerFieldX = (plydaar[target_player].ply_x >> MAZE_FIELD_SHIFT) | 1;
	drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 0, 0, 0);
	if (wantedDirChar == 'e' && canEast == 0 && canSouth == 0 && canWest) {
		do {
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
			if (canWest == 0)
				break;
			playerFieldX -= 2;
			if (playerFieldX <= 0)
				break;
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
			if (canSouth) {
				plydaar[player].dr_field[0].y = playerFieldY;
				plydaar[player].dr_field[0].x = playerFieldX;
				do {
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canSouth == 0) {
						playerFieldY = plydaar[player].dr_field[0].y;
						break;
					}
					playerFieldY += 2;
					if (playerFieldY > MAZE_MAX_SIZE-1) {
						playerFieldY = plydaar[player].dr_field[0].y;
						break;
					}
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canSouth == 0 && canEast == 0) {
						playerFieldY = plydaar[player].dr_field[0].y;
						break;
					}
					if (canEast) {
						plydaar[player].dr_field[1].y = playerFieldY;
						plydaar[player].dr_field[1].x = playerFieldX;
						plydaar[player].dr_field[2].y = playerFieldY;
						plydaar[player].dr_field[2].x = playerFieldX + 2;
						plydaar[player].dr_field[3].y = 0;
						plydaar[player].dr_dir[0] = PLAYER_DIR_WEST;
						plydaar[player].dr_dir[1] = PLAYER_DIR_SOUTH;
						plydaar[player].dr_dir[2] = PLAYER_DIR_EAST;
						plydaar[player].dr_dir[3] = -1;
						plydaar[player].dr_fieldIndex = 0;
						return(YES);
					}
				} while (canSouth);
				plydaar[player].dr_dir[0] = 0;
				plydaar[player].dr_fieldIndex = 0;
				return(NO);
			}
		} while (canWest);
		plydaar[player].dr_dir[0] = 0;
		plydaar[player].dr_fieldIndex = 0;
		return(NO);
	}
	else if (wantedDirChar == 'w' && canWest == 0 && canSouth == 0 && canEast) {
		do {
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
			if (canEast == 0)
				break;
			playerFieldX += 2;
			if (playerFieldX > MAZE_MAX_SIZE-1)
				break;
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
			if (canSouth) {
				plydaar[player].dr_field[0].y = playerFieldY;
				plydaar[player].dr_field[0].x = playerFieldX;
				do {
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canSouth == 0) {
						playerFieldY = plydaar[player].dr_field[0].y;
						break;
					}
					playerFieldY += 2;
					if (playerFieldY > MAZE_MAX_SIZE-1) {
						playerFieldY = plydaar[player].dr_field[0].y;
						break;
					}
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canSouth == 0 && canWest == 0) {
						playerFieldY = plydaar[player].dr_field[0].y;
						break;
					}
					if (canWest) {
						plydaar[player].dr_field[1].y = playerFieldY;
						plydaar[player].dr_field[1].x = playerFieldX;
						plydaar[player].dr_field[2].y = playerFieldY;
						plydaar[player].dr_field[2].x = playerFieldX - 2;
						plydaar[player].dr_field[3].y = 0;
						plydaar[player].dr_dir[0] = PLAYER_DIR_EAST;
						plydaar[player].dr_dir[1] = PLAYER_DIR_SOUTH;
						plydaar[player].dr_dir[2] = PLAYER_DIR_WEST;
						plydaar[player].dr_dir[3] = -1;
						plydaar[player].dr_fieldIndex = 0;
						return(YES);
					}
				} while (canSouth);
				plydaar[player].dr_dir[0] = 0;
				plydaar[player].dr_fieldIndex = 0;
				return(NO);
			}
		} while (canEast);
		plydaar[player].dr_dir[0] = 0;
		plydaar[player].dr_fieldIndex = 0;
		return(NO);
	}
	else if (canSouth) {
		do {
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
			if (canSouth == 0)
				break;
			playerFieldY += 2;
			if (playerFieldY > MAZE_MAX_SIZE-1)
				break;
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
			if (canSouth == 0 && canEast == 0 && canWest == 0)
				break;
			if (wantedDirChar == 'w' && canWest) {
				plydaar[player].dr_field[0].y = playerFieldY;
				plydaar[player].dr_field[0].x = playerFieldX;
				do {
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canWest == 0) {
						playerFieldX = plydaar[player].dr_field[0].x;
						break;
					}
					playerFieldX -= 2;
					if (playerFieldX <= 0) {
						playerFieldX = plydaar[player].dr_field[0].x;
						break;
					}
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canNorth == 0 && canWest == 0) {
						playerFieldX = plydaar[player].dr_field[0].x;
						break;
					}
					if (canNorth) {
						plydaar[player].dr_field[1].y = playerFieldY;
						plydaar[player].dr_field[1].x = playerFieldX;
						do {
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canNorth == 0) {
								playerFieldY = plydaar[player].dr_field[1].y;
								break;
							}
							playerFieldY -= 2;
							if (playerFieldY <= 0) {
								playerFieldY = plydaar[player].dr_field[1].y;
								break;
							}
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canNorth == 0 && canEast == 0 && canWest == 0) {	/* dead end? */
								playerFieldY = plydaar[player].dr_field[1].y;
								break;
							}
							else if (playerFieldX == targetPlayerFieldX || canNorth || canEast || canWest) {
								plydaar[player].dr_field[2].y = playerFieldY;
								plydaar[player].dr_field[2].x = playerFieldX;
								plydaar[player].dr_field[3].y = 0;
								plydaar[player].dr_dir[0] = PLAYER_DIR_SOUTH;
								plydaar[player].dr_dir[1] = PLAYER_DIR_WEST;
								plydaar[player].dr_dir[2] = PLAYER_DIR_NORTH+256;
								plydaar[player].dr_dir[3] = -1;
								plydaar[player].dr_fieldIndex = 0;
								return(YES);
							}
						} while (canNorth);
					}
				} while (canWest);
			}
			else if (wantedDirChar == 'e' && canEast) {
				plydaar[player].dr_field[0].y = playerFieldY;
				plydaar[player].dr_field[0].x = playerFieldX;
				do {
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canEast == 0) {
						playerFieldX = plydaar[player].dr_field[0].x;
						break;
					}
					playerFieldX += 2;
					if (playerFieldX > MAZE_MAX_SIZE-1) {
						playerFieldX = plydaar[player].dr_field[0].x;
						break;
					}
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canNorth == 0 && canEast == 0) {
						playerFieldX = plydaar[player].dr_field[0].x;
						break;
					}
					if (canNorth) {
						plydaar[player].dr_field[1].y = playerFieldY;
						plydaar[player].dr_field[1].x = playerFieldX;
						do {
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canNorth == 0) {
								playerFieldY = plydaar[player].dr_field[1].y;
								break;
							}
							playerFieldY -= 2;
							if (playerFieldY <= 0) {
								playerFieldY = plydaar[player].dr_field[1].y;
								break;
							}
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canNorth == 0 && canEast == 0 && canWest == 0) {	/* dead end? */
								playerFieldY = plydaar[player].dr_field[1].y;
								break;
							}
							else if (playerFieldX == targetPlayerFieldX || canNorth || canEast || canWest) {
								plydaar[player].dr_field[2].y = playerFieldY;
								plydaar[player].dr_field[2].x = playerFieldX;
								plydaar[player].dr_field[3].y = 0;
								plydaar[player].dr_dir[0] = PLAYER_DIR_SOUTH;
								plydaar[player].dr_dir[1] = PLAYER_DIR_EAST;
								plydaar[player].dr_dir[2] = PLAYER_DIR_NORTH+256;
								plydaar[player].dr_dir[3] = -1;
								plydaar[player].dr_fieldIndex = 0;
								return(YES);
							}
						} while (canNorth);
					}
				} while (canEast);
			}
		} while (canSouth);
	}
	playerFieldY = (plydaar[player].ply_y >> MAZE_FIELD_SHIFT) | 1;
	playerFieldX = (plydaar[player].ply_x >> MAZE_FIELD_SHIFT) | 1;
	drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 0, 0, 0);
	if (wantedDirChar == 'w' && canSouth) {
		do {
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
			if (canSouth == 0)
				break;
			playerFieldY += 2;
			if (playerFieldY > MAZE_MAX_SIZE-1)
				break;
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
			if (canWest) {
				plydaar[player].dr_field[0].y = playerFieldY;
				plydaar[player].dr_field[0].x = playerFieldX;
				do {
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canWest == 0) {
						playerFieldX = plydaar[player].dr_field[0].x;
						break;
					}
					playerFieldX -= 2;
					if (playerFieldX <= 0) {
						playerFieldX = plydaar[player].dr_field[0].x;
						break;
					}
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canWest == 0 && canSouth == 0) {
						playerFieldX = plydaar[player].dr_field[0].x;
						break;
					}
					if (canSouth) {
						plydaar[player].dr_field[1].y = playerFieldY;
						plydaar[player].dr_field[1].x = playerFieldX;
						do {
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canSouth == 0) {
								playerFieldY = plydaar[player].dr_field[1].y;
								break;
							}
							playerFieldY += 2;
							if (playerFieldY > MAZE_MAX_SIZE-1) {
								playerFieldY = plydaar[player].dr_field[1].y;
								break;
							}
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canSouth == 0 && canEast == 0) {
								playerFieldY = plydaar[player].dr_field[1].y;
								break;
							}
							if (canEast) {
								plydaar[player].dr_field[2].y = playerFieldY;
								plydaar[player].dr_field[2].x = playerFieldX;
								plydaar[player].dr_field[3].y = playerFieldY;
								plydaar[player].dr_field[3].x = playerFieldX + 2;
								plydaar[player].dr_field[4].y = 0;
								plydaar[player].dr_dir[0] = PLAYER_DIR_SOUTH;
								plydaar[player].dr_dir[1] = PLAYER_DIR_WEST;
								plydaar[player].dr_dir[2] = PLAYER_DIR_SOUTH;
								plydaar[player].dr_dir[3] = PLAYER_DIR_EAST;
								plydaar[player].dr_dir[4] = -1;
								plydaar[player].dr_fieldIndex = 0;
								return(YES);
							}
						} while (canSouth);
						plydaar[player].dr_dir[0] = 0;
						plydaar[player].dr_fieldIndex = 0;
						return(NO);
					}
				} while (canWest);
				plydaar[player].dr_dir[0] = 0;
				plydaar[player].dr_fieldIndex = 0;
				return(NO);
			}
		} while (canSouth);
		plydaar[player].dr_dir[0] = 0;
		plydaar[player].dr_fieldIndex = 0;
		return(NO);
	}
	else if (wantedDirChar == 'e' && canSouth) {
		do {
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
			if (canSouth == 0)
				break;
			playerFieldY += 2;
			if (playerFieldY > MAZE_MAX_SIZE-1)
				break;
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
			if (canEast) {
				plydaar[player].dr_field[0].y = playerFieldY;
				plydaar[player].dr_field[0].x = playerFieldX;
				do {
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canEast == 0) {
						playerFieldX = plydaar[player].dr_field[0].x;
						break;
					}
					playerFieldX += 2;
					if (playerFieldX > MAZE_MAX_SIZE-1) {
						playerFieldX = plydaar[player].dr_field[0].x;
						break;
					}
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canEast == 0 && canSouth == 0) {
						playerFieldX = plydaar[player].dr_field[0].x;
						break;
					}
					if (canSouth) {
						plydaar[player].dr_field[1].y = playerFieldY;
						plydaar[player].dr_field[1].x = playerFieldX;
						do {
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canSouth == 0) {
								playerFieldY = plydaar[player].dr_field[1].y;
								break;
							}
							playerFieldY += 2;
							if (playerFieldY > MAZE_MAX_SIZE-1) {
								playerFieldY = plydaar[player].dr_field[1].y;
								break;
							}
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canSouth == 0 && canWest == 0) {
								playerFieldY = plydaar[player].dr_field[1].y;
								break;
							}
							if (canWest) {
								plydaar[player].dr_field[2].y = playerFieldY;
								plydaar[player].dr_field[2].x = playerFieldX;
								plydaar[player].dr_field[3].y = playerFieldY;
								plydaar[player].dr_field[3].x = playerFieldX - 2;
								plydaar[player].dr_field[4].y = 0;
								plydaar[player].dr_dir[0] = PLAYER_DIR_SOUTH;
								plydaar[player].dr_dir[1] = PLAYER_DIR_EAST;
								plydaar[player].dr_dir[2] = PLAYER_DIR_SOUTH;
								plydaar[player].dr_dir[3] = PLAYER_DIR_WEST;
								plydaar[player].dr_dir[4] = -1;
								plydaar[player].dr_fieldIndex = 0;
								return(YES);
							}
						} while (canSouth);
						plydaar[player].dr_dir[0] = 0;
						plydaar[player].dr_fieldIndex = 0;
						return(NO);
					}
				} while (canEast);
				plydaar[player].dr_dir[0] = 0;
				plydaar[player].dr_fieldIndex = 0;
				return(NO);
			}
		} while (canSouth);
		plydaar[player].dr_dir[0] = 0;
		plydaar[player].dr_fieldIndex = 0;
		return(NO);
	}
	else {
		plydaar[player].dr_dir[0] = 0;
		plydaar[player].dr_fieldIndex = 0;
		return(NO);
	}
}

/* ============ F1128E (game text 0x1128e) ============ */
/* drone_sub_ninja_east */
drneast(player, wantedDirChar)
int player, wantedDirChar;
{
	int canNorth, canSouth, canEast, canWest;
	int playerFieldY, playerFieldX, targetPlayerFieldY, targetPlayerFieldX;
	int unusedField, target_player;

	plydaar[player].dr_fieldIndex = 0;
	plydaar[player].dr_upRotationCounter = 0;
	plydaar[player].dr_rotateCounter = 0;
	plydaar[player].dr_dir[0] = 0;
	plydaar[player].dr_field[0].y = 0;
	target_player = plydaar[player].dr_currentTarget;
	playerFieldY = (plydaar[player].ply_y >> MAZE_FIELD_SHIFT) | 1;
	playerFieldX = (plydaar[player].ply_x >> MAZE_FIELD_SHIFT) | 1;
	targetPlayerFieldY = (plydaar[target_player].ply_y >> MAZE_FIELD_SHIFT) | 1;
	targetPlayerFieldX = (plydaar[target_player].ply_x >> MAZE_FIELD_SHIFT) | 1;
	drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 0, 0, 0);
	if (wantedDirChar == 'n' && canNorth == 0 && canEast == 0 && canSouth != 0) {
		do {
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
			if (canSouth == 0)
				break;
			playerFieldY += 2;
			if (playerFieldY > MAZE_MAX_SIZE-1)
				break;
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
			if (canEast) {
				plydaar[player].dr_field[0].y = playerFieldY;
				plydaar[player].dr_field[0].x = playerFieldX;
				do {
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canEast == 0) {
						playerFieldX = plydaar[player].dr_field[0].x;
						break;
					}
					playerFieldX += 2;
					if (playerFieldX > MAZE_MAX_SIZE-1) {
						playerFieldX = plydaar[player].dr_field[0].x;
						break;
					}
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canEast == 0 && canNorth == 0) {
						playerFieldX = plydaar[player].dr_field[0].x;
						break;
					}
					if (canNorth) {
						plydaar[player].dr_field[1].y = playerFieldY;
						plydaar[player].dr_field[1].x = playerFieldX;
						do {
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canNorth == 0) {
								playerFieldY = plydaar[player].dr_field[1].y;
								break;
							}
							playerFieldY -= 2;
							if (playerFieldY <= 0) {
								playerFieldY = plydaar[player].dr_field[1].y;
								break;
							}
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canNorth == 0 && canWest == 0) {
								playerFieldY = plydaar[player].dr_field[1].y;
								break;
							}
							if (canWest) {
								plydaar[player].dr_field[2].y = playerFieldY;
								plydaar[player].dr_field[2].x = playerFieldX;
								plydaar[player].dr_field[3].y = playerFieldY;
								plydaar[player].dr_field[3].x = playerFieldX - 2;
								plydaar[player].dr_field[4].y = 0;
								plydaar[player].dr_dir[0] = PLAYER_DIR_SOUTH;
								plydaar[player].dr_dir[1] = PLAYER_DIR_EAST;
								plydaar[player].dr_dir[2] = PLAYER_DIR_NORTH+256;
								plydaar[player].dr_dir[3] = PLAYER_DIR_WEST;
								plydaar[player].dr_dir[4] = -1;
								plydaar[player].dr_fieldIndex = 0;
								return (1);
							}
						} while (canNorth);
						plydaar[player].dr_dir[0] = 0;
						plydaar[player].dr_fieldIndex = 0;
						return (0);
					}
				} while (canEast);
				plydaar[player].dr_dir[0] = 0;
				plydaar[player].dr_fieldIndex = 0;
				return (0);
			}
		} while (canSouth);
		plydaar[player].dr_dir[0] = 0;
		plydaar[player].dr_fieldIndex = 0;
		return (0);
	}
	else if (wantedDirChar == 's' && canSouth == 0 && canEast == 0 && canNorth != 0) {
		do {
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
			if (canNorth == 0)
				break;
			playerFieldY -= 2;
			if (playerFieldY <= 0)
				break;
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
			if (canEast) {
				plydaar[player].dr_field[0].y = playerFieldY;
				plydaar[player].dr_field[0].x = playerFieldX;
				do {
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canEast == 0) {
						playerFieldY = plydaar[player].dr_field[0].y;
						break;
					}
					playerFieldX += 2;
					if (playerFieldX > MAZE_MAX_SIZE-1) {
						playerFieldX = plydaar[player].dr_field[0].x;
						break;
					}
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canEast == 0 && canSouth == 0) {
						playerFieldX = plydaar[player].dr_field[0].x;
						break;
					}
					if (canSouth) {
						plydaar[player].dr_field[1].y = playerFieldY;
						plydaar[player].dr_field[1].x = playerFieldX;
						do {
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canSouth == 0) {
								playerFieldY = plydaar[player].dr_field[1].y;
								break;
							}
							playerFieldY += 2;
							if (playerFieldY > MAZE_MAX_SIZE-1) {
								playerFieldY = plydaar[player].dr_field[1].y;
								break;
							}
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canSouth == 0 && canWest == 0) {
								playerFieldY = plydaar[player].dr_field[1].y;
								break;
							}
							if (canWest) {
								plydaar[player].dr_field[2].y = playerFieldY;
								plydaar[player].dr_field[2].x = playerFieldX;
								plydaar[player].dr_field[3].y = playerFieldY;
								plydaar[player].dr_field[3].x = playerFieldX - 2;
								plydaar[player].dr_field[4].y = 0;
								plydaar[player].dr_dir[0] = PLAYER_DIR_NORTH+256;
								plydaar[player].dr_dir[1] = PLAYER_DIR_EAST;
								plydaar[player].dr_dir[2] = PLAYER_DIR_SOUTH;
								plydaar[player].dr_dir[3] = PLAYER_DIR_WEST;
								plydaar[player].dr_dir[4] = -1;
								plydaar[player].dr_fieldIndex = 0;
								return (1);
							}
						} while (canSouth);
						plydaar[player].dr_dir[0] = 0;
						plydaar[player].dr_fieldIndex = 0;
						return (0);
					}
				} while (canEast);
				plydaar[player].dr_dir[0] = 0;
				plydaar[player].dr_fieldIndex = 0;
				return (0);
			}
		} while (canNorth);
		plydaar[player].dr_dir[0] = 0;
		plydaar[player].dr_fieldIndex = 0;
		return (0);
	}
	else if (canEast) {
		do {
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
			if (canEast == 0)
				break;
			playerFieldX += 2;
			if (playerFieldX > MAZE_MAX_SIZE-1)
				break;
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
			if (wantedDirChar == 'n' && canNorth) {
				plydaar[player].dr_field[0].y = playerFieldY;
				plydaar[player].dr_field[0].x = playerFieldX;
				do {
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canNorth == 0) {
						playerFieldY = plydaar[player].dr_field[0].y;
						break;
					}
					playerFieldY -= 2;
					if (playerFieldY <= 0) {
						playerFieldY = plydaar[player].dr_field[0].y;
						break;
					}
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canNorth == 0 && canWest == 0) {
						playerFieldY = plydaar[player].dr_field[0].y;
						break;
					}
					if (canWest) {
						plydaar[player].dr_field[1].y = playerFieldY;
						plydaar[player].dr_field[1].x = playerFieldX;
						do {
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canWest == 0) {
								playerFieldX = plydaar[player].dr_field[1].x;
								break;
							}
							playerFieldX -= 2;
							if (playerFieldX <= 0) {
								playerFieldX = plydaar[player].dr_field[1].x;
								break;
							}
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canWest == 0 && canNorth == 0 && canSouth == 0) {	/* dead end? */
								playerFieldX = plydaar[player].dr_field[1].x;
								break;
							}
							else if (playerFieldY == targetPlayerFieldY || canWest || canNorth || canSouth) {
								plydaar[player].dr_field[2].y = playerFieldY;
								plydaar[player].dr_field[2].x = playerFieldX;
								plydaar[player].dr_field[3].y = 0;
								plydaar[player].dr_dir[0] = PLAYER_DIR_EAST;
								plydaar[player].dr_dir[1] = PLAYER_DIR_NORTH+256;
								plydaar[player].dr_dir[2] = PLAYER_DIR_WEST;
								plydaar[player].dr_dir[3] = -1;
								plydaar[player].dr_fieldIndex = 0;
								return (1);
							}
						} while (canWest);
					}
				} while (canNorth);
			}
			else if (wantedDirChar == 's' && canSouth) {
				plydaar[player].dr_field[0].y = playerFieldY;
				plydaar[player].dr_field[0].x = playerFieldX;
				do {
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canSouth == 0)
						break;
					playerFieldY += 2;
					if (playerFieldY > MAZE_MAX_SIZE-1) {
						playerFieldY = plydaar[player].dr_field[0].y;
						break;
					}
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canSouth == 0 && canWest == 0) {
						playerFieldY = plydaar[player].dr_field[0].y;
						break;
					}
					if (canWest) {
						plydaar[player].dr_field[1].y = playerFieldY;
						plydaar[player].dr_field[1].x = playerFieldX;
						do {
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canWest == 0) {
								playerFieldX = plydaar[player].dr_field[1].x;
								break;
							}
							playerFieldX -= 2;
							if (playerFieldX <= 0) {
								playerFieldX = plydaar[player].dr_field[1].x;
								break;
							}
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canNorth == 0 && canWest == 0 && canSouth == 0) {	/* dead end? */
								playerFieldX = plydaar[player].dr_field[1].x;
								break;
							}
							else if (playerFieldY == targetPlayerFieldY || canWest || canNorth || canSouth) {
								plydaar[player].dr_field[2].y = playerFieldY;
								plydaar[player].dr_field[2].x = playerFieldX;
								plydaar[player].dr_field[3].y = 0;
								plydaar[player].dr_dir[0] = PLAYER_DIR_EAST;
								plydaar[player].dr_dir[1] = PLAYER_DIR_SOUTH;
								plydaar[player].dr_dir[2] = PLAYER_DIR_WEST;
								plydaar[player].dr_dir[3] = -1;
								plydaar[player].dr_fieldIndex = 0;
								return (1);
							}
						} while (canWest);
					}
				} while (canSouth);
			}
		} while (canEast);
	}
	playerFieldY = (plydaar[player].ply_y >> MAZE_FIELD_SHIFT) | 1;
	playerFieldX = (plydaar[player].ply_x >> MAZE_FIELD_SHIFT) | 1;
	drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 0, 0, 0);
	if (wantedDirChar == 'n' && canEast) {
		do {
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
			if (canEast == 0)
				break;
			playerFieldX += 2;
			if (playerFieldX > MAZE_MAX_SIZE-1)
				break;
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
			if (canEast == 0 && canSouth == 0)
				break;
			if (canSouth) {
				plydaar[player].dr_field[0].y = playerFieldY;
				plydaar[player].dr_field[0].x = playerFieldX;
				do {
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canSouth == 0) {
						playerFieldY = plydaar[player].dr_field[0].y;
						break;
					}
					playerFieldY += 2;
					if (playerFieldY > MAZE_MAX_SIZE-1) {
						playerFieldY = plydaar[player].dr_field[0].y;
						break;
					}
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canSouth == 0 && canEast == 0) {
						playerFieldY = plydaar[player].dr_field[0].y;
						break;
					}
					if (canEast) {
						plydaar[player].dr_field[1].y = playerFieldY;
						plydaar[player].dr_field[1].x = playerFieldX;
						do {
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canEast == 0) {
								playerFieldX = plydaar[player].dr_field[1].x;
								break;
							}
							playerFieldX += 2;
							if (playerFieldX > MAZE_MAX_SIZE-1) {
								playerFieldX = plydaar[player].dr_field[1].x;
								break;
							}
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canEast == 0 && canNorth == 0) {
								playerFieldX = plydaar[player].dr_field[1].x;
								break;
							}
							if (canNorth) {
								plydaar[player].dr_field[2].y = playerFieldY;
								plydaar[player].dr_field[2].x = playerFieldX;
								plydaar[player].dr_field[3].y = playerFieldY - 2;
								plydaar[player].dr_field[3].x = playerFieldX;
								plydaar[player].dr_field[4].y = 0;
								plydaar[player].dr_dir[0] = PLAYER_DIR_EAST;
								plydaar[player].dr_dir[1] = PLAYER_DIR_SOUTH;
								plydaar[player].dr_dir[2] = PLAYER_DIR_EAST;
								plydaar[player].dr_dir[3] = PLAYER_DIR_NORTH+256;
								plydaar[player].dr_dir[4] = -1;
								plydaar[player].dr_fieldIndex = 0;
								return (1);
							}
						} while (canEast);
						plydaar[player].dr_dir[0] = 0;
						plydaar[player].dr_fieldIndex = 0;
						return (0);
					}
				} while (canSouth);
				plydaar[player].dr_dir[0] = 0;
				plydaar[player].dr_fieldIndex = 0;
				return (0);
			}
		} while (canEast);
		plydaar[player].dr_dir[0] = 0;
		plydaar[player].dr_fieldIndex = 0;
		return (0);
	}
	else if (wantedDirChar == 's' && canEast) {
		do {
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
			if (canEast == 0)
				break;
			playerFieldX += 2;
			if (playerFieldX > MAZE_MAX_SIZE-1)
				break;
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
			if (canEast == 0 && canNorth == 0)
				break;
			if (canNorth) {
				plydaar[player].dr_field[0].y = playerFieldY;
				plydaar[player].dr_field[0].x = playerFieldX;
				do {
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canNorth == 0) {
						playerFieldY = plydaar[player].dr_field[0].y;
						break;
					}
					playerFieldY -= 2;
					if (playerFieldY <= 0) {
						playerFieldY = plydaar[player].dr_field[0].y;
						break;
					}
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canNorth == 0 && canEast == 0) {
						playerFieldY = plydaar[player].dr_field[0].y;
						break;
					}
					if (canEast) {
						plydaar[player].dr_field[1].y = playerFieldY;
						plydaar[player].dr_field[1].x = playerFieldX;
						do {
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canEast == 0) {
								playerFieldX = plydaar[player].dr_field[1].x;
								break;
							}
							playerFieldX += 2;
							if (playerFieldX > MAZE_MAX_SIZE-1) {
								playerFieldX = plydaar[player].dr_field[1].y;
								break;
							}
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canEast == 0 && canSouth == 0) {
								playerFieldX = plydaar[player].dr_field[1].x;
								break;
							}
							if (canSouth) {
								plydaar[player].dr_field[2].y = playerFieldY;
								plydaar[player].dr_field[2].x = playerFieldX;
								plydaar[player].dr_field[3].y = playerFieldY + 2;
								plydaar[player].dr_field[3].x = playerFieldX;
								plydaar[player].dr_field[4].y = 0;
								plydaar[player].dr_dir[0] = PLAYER_DIR_EAST;
								plydaar[player].dr_dir[1] = PLAYER_DIR_NORTH+256;
								plydaar[player].dr_dir[2] = PLAYER_DIR_EAST;
								plydaar[player].dr_dir[3] = PLAYER_DIR_SOUTH;
								plydaar[player].dr_dir[4] = -1;
								plydaar[player].dr_fieldIndex = 0;
								return (1);
							}
						} while (canEast);
						plydaar[player].dr_dir[0] = 0;
						plydaar[player].dr_fieldIndex = 0;
						return (0);
					}
				} while (canNorth);
				plydaar[player].dr_dir[0] = 0;
				plydaar[player].dr_fieldIndex = 0;
				return (0);
			}
		} while (canEast);
		plydaar[player].dr_dir[0] = 0;
		plydaar[player].dr_fieldIndex = 0;
		return (0);
	}
	else {
		plydaar[player].dr_dir[0] = 0;
		plydaar[player].dr_fieldIndex = 0;
		return (0);
	}
}

/* ============ F12B6A (game text 0x12b6a) ============ */
/* drone_sub_ninja_west */
drnwest(player, wantedDirChar)
int player, wantedDirChar;
{
	int canNorth, canSouth, canEast, canWest;
	int playerFieldY, playerFieldX, targetPlayerFieldY, targetPlayerFieldX;
	int unusedField, target_player;

	plydaar[player].dr_fieldIndex = 0;
	plydaar[player].dr_upRotationCounter = 0;
	plydaar[player].dr_rotateCounter = 0;
	plydaar[player].dr_dir[0] = 0;
	plydaar[player].dr_field[0].y = 0;
	target_player = plydaar[player].dr_currentTarget;
	playerFieldY = (plydaar[player].ply_y >> MAZE_FIELD_SHIFT) | 1;
	playerFieldX = (plydaar[player].ply_x >> MAZE_FIELD_SHIFT) | 1;
	targetPlayerFieldY = (plydaar[target_player].ply_y >> MAZE_FIELD_SHIFT) | 1;
	targetPlayerFieldX = (plydaar[target_player].ply_x >> MAZE_FIELD_SHIFT) | 1;
	drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 0, 0, 0);
	if (wantedDirChar == 'n' && canNorth == 0 && canWest == 0 && canSouth != 0) {
		do {
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
			if (canSouth == 0)
				break;
			playerFieldY += 2;
			if (playerFieldY > MAZE_MAX_SIZE-1)
				break;
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
			if (canSouth == 0 && canWest == 0)
				break;
			if (canWest) {
				plydaar[player].dr_field[0].y = playerFieldY;
				plydaar[player].dr_field[0].x = playerFieldX;
				do {
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canWest == 0) {
						playerFieldX = plydaar[player].dr_field[0].x;
						break;
					}
					playerFieldX -= 2;
					if (playerFieldX <= 0) {
						playerFieldX = plydaar[player].dr_field[0].x;
						break;
					}
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canWest == 0 && canNorth == 0) {
						playerFieldX = plydaar[player].dr_field[0].x;
						break;
					}
					if (canNorth) {
						plydaar[player].dr_field[1].y = playerFieldY;
						plydaar[player].dr_field[1].x = playerFieldX;
						do {
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canNorth == 0) {
								playerFieldY = plydaar[player].dr_field[1].y;
								break;
							}
							playerFieldY -= 2;
							if (playerFieldY <= 0) {
								playerFieldY = plydaar[player].dr_field[1].y;
								break;
							}
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canNorth == 0 && canEast == 0) {
								playerFieldY = plydaar[player].dr_field[1].y;
								break;
							}
							if (canEast) {
								plydaar[player].dr_field[2].y = playerFieldY;
								plydaar[player].dr_field[2].x = playerFieldX;
								plydaar[player].dr_field[3].y = playerFieldY;
								plydaar[player].dr_field[3].x = playerFieldX + 2;
								plydaar[player].dr_field[4].y = 0;
								plydaar[player].dr_dir[0] = PLAYER_DIR_SOUTH;
								plydaar[player].dr_dir[1] = PLAYER_DIR_WEST;
								plydaar[player].dr_dir[2] = PLAYER_DIR_NORTH+256;
								plydaar[player].dr_dir[3] = PLAYER_DIR_EAST;
								plydaar[player].dr_dir[4] = -1;
								plydaar[player].dr_fieldIndex = 0;
								return (1);
							}
						} while (canNorth);
						plydaar[player].dr_dir[0] = 0;
						plydaar[player].dr_fieldIndex = 0;
						return (0);
					}
				} while (canWest);
				plydaar[player].dr_dir[0] = 0;
				plydaar[player].dr_fieldIndex = 0;
				return (0);
			}
		} while (canSouth);
		plydaar[player].dr_dir[0] = 0;
		plydaar[player].dr_fieldIndex = 0;
		return (0);
	}
	else if (wantedDirChar == 's' && canSouth == 0 && canWest == 0 && canNorth != 0) {
		do {
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
			if (canNorth == 0)
				break;
			playerFieldY -= 2;
			if (playerFieldY <= 0)
				break;
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
			if (canNorth == 0 && canWest == 0)
				break;
			if (canWest) {
				plydaar[player].dr_field[0].y = playerFieldY;
				plydaar[player].dr_field[0].x = playerFieldX;
				do {
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canWest == 0) {
						playerFieldX = plydaar[player].dr_field[0].x;
						break;
					}
					playerFieldX -= 2;
					if (playerFieldX <= 0) {
						playerFieldX = plydaar[player].dr_field[0].x;
						break;
					}
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canWest == 0 && canSouth == 0) {
						playerFieldX = plydaar[player].dr_field[0].x;
						break;
					}
					if (canSouth) {
						plydaar[player].dr_field[1].y = playerFieldY;
						plydaar[player].dr_field[1].x = playerFieldX;
						do {
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canSouth == 0) {
								playerFieldY = plydaar[player].dr_field[1].y;
								break;
							}
							playerFieldY += 2;
							if (playerFieldY > MAZE_MAX_SIZE-1) {
								playerFieldY = plydaar[player].dr_field[1].y;
								break;
							}
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canSouth == 0 && canEast == 0) {
								playerFieldY = plydaar[player].dr_field[1].y;
								break;
							}
							if (canEast) {
								plydaar[player].dr_field[2].y = playerFieldY;
								plydaar[player].dr_field[2].x = playerFieldX;
								plydaar[player].dr_field[3].y = playerFieldY;
								plydaar[player].dr_field[3].x = playerFieldX + 2;
								plydaar[player].dr_field[4].y = 0;
								plydaar[player].dr_dir[0] = PLAYER_DIR_NORTH+256;
								plydaar[player].dr_dir[1] = PLAYER_DIR_WEST;
								plydaar[player].dr_dir[2] = PLAYER_DIR_SOUTH;
								plydaar[player].dr_dir[3] = PLAYER_DIR_EAST;
								plydaar[player].dr_dir[4] = -1;
								plydaar[player].dr_fieldIndex = 0;
								return (1);
							}
						} while (canSouth);
						plydaar[player].dr_dir[0] = 0;
						plydaar[player].dr_fieldIndex = 0;
						return (0);
					}
				} while (canWest);
				plydaar[player].dr_dir[0] = 0;
				plydaar[player].dr_fieldIndex = 0;
				return (0);
			}
		} while (canNorth);
		plydaar[player].dr_dir[0] = 0;
		plydaar[player].dr_fieldIndex = 0;
		return (0);
	}
	else if (canWest) {
		do {
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
			if (canWest == 0)
				break;
			playerFieldX -= 2;
			if (playerFieldX <= 0)
				break;
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
			if (wantedDirChar == 'n' && canNorth) {
				plydaar[player].dr_field[0].y = playerFieldY;
				plydaar[player].dr_field[0].x = playerFieldX;
				do {
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canNorth == 0) {
						playerFieldY = plydaar[player].dr_field[0].y;
						break;
					}
					playerFieldY -= 2;
					if (playerFieldY <= 0) {
						playerFieldY = plydaar[player].dr_field[0].y;
						break;
					}
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canNorth == 0 && canEast == 0) {
						playerFieldY = plydaar[player].dr_field[0].y;
						break;
					}
					if (canEast) {
						plydaar[player].dr_field[1].y = playerFieldY;
						plydaar[player].dr_field[1].x = playerFieldX;
						do {
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canEast == 0) {
								playerFieldX = plydaar[player].dr_field[1].x;
								break;
							}
							playerFieldX += 2;
							if (playerFieldX > MAZE_MAX_SIZE-1) {
								playerFieldX = plydaar[player].dr_field[1].x;
								break;
							}
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canWest == 0 && canEast == 0 && canNorth == 0) {	/* dead end? */
								playerFieldX = plydaar[player].dr_field[1].x;
								break;
							}
							else if (playerFieldY == targetPlayerFieldY || canEast || canWest || canNorth) {
								plydaar[player].dr_field[2].y = playerFieldY;
								plydaar[player].dr_field[2].x = playerFieldX;
								plydaar[player].dr_field[3].y = 0;
								plydaar[player].dr_dir[0] = PLAYER_DIR_WEST;
								plydaar[player].dr_dir[1] = PLAYER_DIR_NORTH+256;
								plydaar[player].dr_dir[2] = PLAYER_DIR_EAST;
								plydaar[player].dr_dir[3] = -1;
								plydaar[player].dr_fieldIndex = 0;
								return (1);
							}
						} while (canEast);
					}
				} while (canNorth);
			}
			else if (wantedDirChar == 's' && canSouth) {
				plydaar[player].dr_field[0].y = playerFieldY;
				plydaar[player].dr_field[0].x = playerFieldX;
				do {
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canSouth == 0) {
						playerFieldY = plydaar[player].dr_field[0].y;
						break;
					}
					playerFieldY += 2;
					if (playerFieldY > MAZE_MAX_SIZE-1) {
						playerFieldY = plydaar[player].dr_field[0].y;
						break;
					}
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canSouth == 0 && canEast == 0) {
						playerFieldY = plydaar[player].dr_field[0].y;
						break;
					}
					if (canEast) {
						plydaar[player].dr_field[1].y = playerFieldY;
						plydaar[player].dr_field[1].x = playerFieldX;
						do {
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canEast == 0) {
								playerFieldX = plydaar[player].dr_field[1].x;
								break;
							}
							playerFieldX += 2;
							if (playerFieldX > MAZE_MAX_SIZE-1) {
								playerFieldX = plydaar[player].dr_field[1].x;
								break;
							}
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canWest == 0 && canEast == 0 && canSouth == 0) {	/* dead end? */
								playerFieldX = plydaar[player].dr_field[1].x;
								break;
							}
							else if (playerFieldY == targetPlayerFieldY || canEast || canSouth || canWest) {
								plydaar[player].dr_field[2].y = playerFieldY;
								plydaar[player].dr_field[2].x = playerFieldX;
								plydaar[player].dr_field[3].y = 0;
								plydaar[player].dr_dir[0] = PLAYER_DIR_WEST;
								plydaar[player].dr_dir[1] = PLAYER_DIR_SOUTH;
								plydaar[player].dr_dir[2] = PLAYER_DIR_EAST;
								plydaar[player].dr_dir[3] = -1;
								plydaar[player].dr_fieldIndex = 0;
								return (1);
							}
						} while (canEast);
					}
				} while (canSouth);
			}
		} while (canWest);
	}
	playerFieldY = (plydaar[player].ply_y >> MAZE_FIELD_SHIFT) | 1;
	playerFieldX = (plydaar[player].ply_x >> MAZE_FIELD_SHIFT) | 1;
	drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 0, 0, 0);
	if (wantedDirChar == 'n' && canWest) {
		do {
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
			if (canWest == 0)
				break;
			playerFieldX -= 2;
			if (playerFieldX <= 0)
				break;
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
			if (canWest == 0 && canSouth == 0)
				break;
			if (canSouth) {
				plydaar[player].dr_field[0].y = playerFieldY;
				plydaar[player].dr_field[0].x = playerFieldX;
				do {
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canSouth == 0) {
						playerFieldY = plydaar[player].dr_field[0].y;
						break;
					}
					playerFieldY += 2;
					if (playerFieldY > MAZE_MAX_SIZE-1) {
						playerFieldY = plydaar[player].dr_field[0].x;
						break;
					}
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canSouth == 0 && canWest == 0) {
						playerFieldY = plydaar[player].dr_field[0].y;
						break;
					}
					if (canWest) {
						plydaar[player].dr_field[1].y = playerFieldY;
						plydaar[player].dr_field[1].x = playerFieldX;
						do {
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canWest == 0) {
								playerFieldX = plydaar[player].dr_field[1].x;
								break;
							}
							playerFieldX -= 2;
							if (playerFieldX <= 0) {
								playerFieldX = plydaar[player].dr_field[1].x;
								break;
							}
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canWest == 0 && canNorth == 0) {
								playerFieldX = plydaar[player].dr_field[1].x;
								break;
							}
							if (canNorth) {
								plydaar[player].dr_field[2].y = playerFieldY;
								plydaar[player].dr_field[2].x = playerFieldX;
								plydaar[player].dr_field[3].y = playerFieldY - 2;
								plydaar[player].dr_field[3].x = playerFieldX;
								plydaar[player].dr_field[4].y = 0;
								plydaar[player].dr_dir[0] = PLAYER_DIR_WEST;
								plydaar[player].dr_dir[1] = PLAYER_DIR_SOUTH;
								plydaar[player].dr_dir[2] = PLAYER_DIR_WEST;
								plydaar[player].dr_dir[3] = PLAYER_DIR_NORTH+256;
								plydaar[player].dr_dir[4] = -1;
								plydaar[player].dr_fieldIndex = 0;
								return (1);
							}
						} while (canWest);
						plydaar[player].dr_dir[0] = 0;
						plydaar[player].dr_fieldIndex = 0;
						return (0);
					}
				} while (canSouth);
				plydaar[player].dr_dir[0] = 0;
				plydaar[player].dr_fieldIndex = 0;
				return (0);
			}
		} while (canWest);
		plydaar[player].dr_dir[0] = 0;
		plydaar[player].dr_fieldIndex = 0;
		return (0);
	}
	else if (wantedDirChar == 's' && canWest) {
		do {
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
			if (canWest == 0)
				break;
			playerFieldX -= 2;
			if (playerFieldX <= 0)
				break;
			drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
			if (canWest == 0 && canNorth == 0)
				break;
			if (canNorth) {
				plydaar[player].dr_field[0].y = playerFieldY;
				plydaar[player].dr_field[0].x = playerFieldX;
				do {
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canNorth == 0) {
						playerFieldY = plydaar[player].dr_field[0].y;
						break;
					}
					playerFieldY -= 2;
					if (playerFieldY <= 0) {
						playerFieldY = plydaar[player].dr_field[0].y;
						break;
					}
					drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
					if (canNorth == 0 && canWest == 0) {
						playerFieldY = plydaar[player].dr_field[0].y;
						break;
					}
					if (canWest) {
						plydaar[player].dr_field[1].y = playerFieldY;
						plydaar[player].dr_field[1].x = playerFieldX;
						do {
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canWest == 0) {
								playerFieldX = plydaar[player].dr_field[1].x;
								break;
							}
							playerFieldX -= 2;
							if (playerFieldX <= 0) {
								playerFieldX = plydaar[player].dr_field[1].x;
								break;
							}
							drchkdr(player, &canNorth, &canSouth, &canEast, &canWest, 1, playerFieldY, playerFieldX);
							if (canWest == 0 && canSouth == 0) {
								playerFieldX = plydaar[player].dr_field[1].x;
								break;
							}
							if (canSouth) {
								plydaar[player].dr_field[2].y = playerFieldY;
								plydaar[player].dr_field[2].x = playerFieldX;
								plydaar[player].dr_field[3].y = playerFieldY + 2;
								plydaar[player].dr_field[3].x = playerFieldX;
								plydaar[player].dr_field[4].y = 0;
								plydaar[player].dr_dir[0] = PLAYER_DIR_WEST;
								plydaar[player].dr_dir[1] = PLAYER_DIR_NORTH+256;
								plydaar[player].dr_dir[2] = PLAYER_DIR_WEST;
								plydaar[player].dr_dir[3] = PLAYER_DIR_SOUTH;
								plydaar[player].dr_dir[4] = -1;
								plydaar[player].dr_fieldIndex = 0;
								return (1);
							}
						} while (canWest);
						plydaar[player].dr_dir[0] = 0;
						plydaar[player].dr_fieldIndex = 0;
						return (0);
					}
				} while (canNorth);
				plydaar[player].dr_dir[0] = 0;
				plydaar[player].dr_fieldIndex = 0;
				return (0);
			}
		} while (canWest);
		plydaar[player].dr_dir[0] = 0;
		plydaar[player].dr_fieldIndex = 0;
		return (0);
	}
	else {
		plydaar[player].dr_dir[0] = 0;
		plydaar[player].dr_fieldIndex = 0;
		return (0);
	}
}

/* ============ F14476 (game text 0x14476) ============ */
/* drone_move_down */
drmvdn(player)
int player;
{
	if (plydaar[player].dr_targetLocked)
		plyjoyz[player] = plydaar[player].dr_joystick = JOYSTICK_BUTTON|JOYSTICK_DOWN;
	else
		plyjoyz[player] = plydaar[player].dr_joystick = JOYSTICK_DOWN;
}

/* ============ F144E2 (game text 0x144e2) ============ */
/* drone_move_upright */
drmvupr(player)
int player;
{
	plydaar[player].dr_upRotationCounter = (256/PLAYER_MOTION_ROTATE)/8-1;	/* /8 = 45 degree turn */
	if (plydaar[player].dr_targetLocked)
		plyjoyz[player] = plydaar[player].dr_joystick = JOYSTICK_BUTTON|JOYSTICK_RIGHT|JOYSTICK_UP;
	else
		plyjoyz[player] = plydaar[player].dr_joystick = JOYSTICK_RIGHT|JOYSTICK_UP;
}

/* ============ F14564 (game text 0x14564) ============ */
/* drone_move_upleft */
drmvupl(player)
int player;
{
	plydaar[player].dr_upRotationCounter = (256/PLAYER_MOTION_ROTATE)/8-1;	/* /8 = 45 degree turn */
	if (plydaar[player].dr_targetLocked)
		plyjoyz[player] = plydaar[player].dr_joystick = JOYSTICK_BUTTON|JOYSTICK_LEFT|JOYSTICK_UP;
	else
		plyjoyz[player] = plydaar[player].dr_joystick = JOYSTICK_LEFT|JOYSTICK_UP;
}

/* ============ F145E6 (game text 0x145e6) ============ */
/* drone_move_up */
drmvup(player)
int player;
{
	if (plydaar[player].dr_targetLocked)
		plyjoyz[player] = plydaar[player].dr_joystick = JOYSTICK_BUTTON|JOYSTICK_UP;
	else
		plyjoyz[player] = plydaar[player].dr_joystick = JOYSTICK_UP;
}

/* ============ F14652 (game text 0x14652) ============ */
/* drone_turn_around */
drturna(player)
int player;
{
	plydaar[player].dr_rotateCounter = (256/PLAYER_MOTION_ROTATE)/2-1;	/* /2 = 180 degree turn */
	if (plydaar[player].dr_targetLocked)
		plyjoyz[player] = plydaar[player].dr_joystick = JOYSTICK_BUTTON|JOYSTICK_RIGHT;
	else
		plyjoyz[player] = plydaar[player].dr_joystick = JOYSTICK_RIGHT;
}
