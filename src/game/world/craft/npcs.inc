/* world/craft/npcs.inc -- People: PERSON(...), PERSON_KIN(...), WARDEN(...),. Owner: CRAFT system.
 *
 * The three crafting teachers. CRAFT owns these entries; the region owners
 * own the rooms. When a region redraws one of these rooms, move the x / y
 * here (keep one free cell in front of the teacher) and put the station
 * decor next to them in the region's data.h:
 *   MAP_BAKERY      (core, Maple Village)  the CHEF: STOVE / BRICK_OVEN are there already
 *   MAP_APOTHECARY  (W-GRIM, Duskmere)     the BREWER: CAULDRON is placed in APOTHECARY_DECOR
 *   MAP_FORGE       (W-FAR, Cindermoor)    the SMITH:  FORGE_ANVIL is placed in FORGE_DECOR
 * Don't add a second SCR_CHEF / SCR_BREWER / SCR_SMITH person anywhere:
 * tools/tests/test_craft.c checks there is at most one of each.
 *
 * The BREWER (world/grim/npcs.inc) and SMITH DAGNY (world/far/npcs.inc) live
 * in their regional NPC tables alongside their rooms. */
    PERSON(MAP_BAKERY, 4, 3, VILLAGER, DOWN, LOOK, CHEF, LSRC_CHEF, "CHEF ROSA", 0),
