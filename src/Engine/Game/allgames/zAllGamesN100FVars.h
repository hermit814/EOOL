#ifndef ZALLGAMESN100FVARS_H
#define ZALLGAMESN100FVARS_H

// ADDED (evilengine, --allgames): Scooby-Doo! Night of 100 Frights' conditional variables (COND assets name them by
// the hash of these names), in the order of that game's zVarEntryTable. The seven it shares by name with Ratatouille
// ("Sound mode", "Music Volume", "SFX Volume", "Memory Card Available", "Vibration is on", "Letter of scene",
// "Room") are left out: Ratatouille's own answer those.
//
// N100F_VAR(id, name, value): value is read from s, the game state in gAllGamesN100F (zAllGames.h), which
// Night of 100 Frights' own code fills once it's ported; until then it's all 0. Ratatouille has no master volume,
// so "Master Volume" is full (10).
#define ALLGAMES_N100F_VARS \
    N100F_VAR(Chances, "Chances", s.chances) \
    N100F_VAR(ScoobySnacks, "Scooby Snacks", s.scoobySnacks) \
    N100F_VAR(MasterVolume, "Master Volume", 10) \
    N100F_VAR(BubbleGum, "Bubble gum", (s.specials >> 0) & 1) \
    N100F_VAR(SoapBar, "Soap bar", (s.specials >> 1) & 1) \
    N100F_VAR(StickyBoots, "Sticky boots", (s.specials >> 2) & 1) \
    N100F_VAR(Plungers, "Plungers", (s.specials >> 3) & 1) \
    N100F_VAR(Slippers, "Slippers", (s.specials >> 4) & 1) \
    N100F_VAR(LampShade, "Lamp shade", (s.specials >> 5) & 1) \
    N100F_VAR(BlackKnight, "Black knight", (s.specials >> 6) & 1) \
    N100F_VAR(FlowerPot, "Flower pos", (s.specials >> 7) & 1) \
    N100F_VAR(DivingHelmet, "Diving helmet", (s.specials >> 8) & 1) \
    N100F_VAR(Spring, "Spring", (s.specials >> 9) & 1) \
    N100F_VAR(LightningBolt, "Lightning bolt", (s.specials >> 10) & 1) \
    N100F_VAR(FootballHelmet, "Football helmet", (s.specials >> 11) & 1) \
    N100F_VAR(Umbrella, "Umbrella", (s.specials >> 12) & 1) \
    N100F_VAR(Shovel, "Shovel", (s.specials >> 13) & 1) \
    N100F_VAR(IsSneaking, "IsSneaking", s.sneaking) \
    N100F_VAR(MapItem, "Map Item Recieved", s.hasMap) \
    N100F_VAR(UnlockedR001, "R001 Unlocked", s.unlockedR001) \
    N100F_VAR(UnlockedS001, "S001 Unlocked", s.unlockedS001) \
    N100F_VAR(PieceCollectedF, "F Piece Collected", (s.puzzlePieces >> 0) & 1) \
    N100F_VAR(PieceCollectedL, "L Piece Collected", (s.puzzlePieces >> 1) & 1) \
    N100F_VAR(PieceCollectedW, "W Piece Collected", (s.puzzlePieces >> 2) & 1) \
    N100F_VAR(PieceCollectedE, "E Piece Collected", (s.puzzlePieces >> 3) & 1) \
    N100F_VAR(PieceCollectedC, "C Piece Collected", (s.puzzlePieces >> 4) & 1) \
    N100F_VAR(PieceCollectedG, "G Piece Collected", (s.puzzlePieces >> 5) & 1) \
    N100F_VAR(PieceCollectedP, "P Piece Collected", (s.puzzlePieces >> 6) & 1) \
    N100F_VAR(PieceCollectedB, "B Piece Collected", (s.puzzlePieces >> 7) & 1) \
    N100F_VAR(PieceCollectedS, "S Piece Collected", (s.puzzlePieces >> 8) & 1) \
    N100F_VAR(PieceCollectedI, "I Piece Collected", (s.puzzlePieces >> 9) & 1) \
    N100F_VAR(PieceCollectedR, "R Piece Collected", (s.puzzlePieces >> 10) & 1) \
    N100F_VAR(PieceCollectedO, "O Piece Collected", (s.puzzlePieces >> 11) & 1) \
    N100F_VAR(PieceCollectedH, "H Piece Collected", (s.puzzlePieces >> 12) & 1) \
    N100F_VAR(UnlockedF001, "F001 Unlocked", s.unlockedF001) \
    N100F_VAR(UnlockedE001, "E001 Unlocked", s.unlockedE001) \
    N100F_VAR(MonsterToken1, "Monster Token 1", (s.monsterTokens >> 0) & 1) \
    N100F_VAR(MonsterToken2, "Monster Token 2", (s.monsterTokens >> 1) & 1) \
    N100F_VAR(MonsterToken3, "Monster Token 3", (s.monsterTokens >> 2) & 1) \
    N100F_VAR(MonsterToken4, "Monster Token 4", (s.monsterTokens >> 3) & 1) \
    N100F_VAR(MonsterToken5, "Monster Token 5", (s.monsterTokens >> 4) & 1) \
    N100F_VAR(MonsterToken6, "Monster Token 6", (s.monsterTokens >> 5) & 1) \
    N100F_VAR(MonsterToken7, "Monster Token 7", (s.monsterTokens >> 6) & 1) \
    N100F_VAR(MonsterToken8, "Monster Token 8", (s.monsterTokens >> 7) & 1) \
    N100F_VAR(MonsterToken9, "Monster Token 9", (s.monsterTokens >> 8) & 1) \
    N100F_VAR(MonsterToken10, "Monster Token 10", (s.monsterTokens >> 9) & 1) \
    N100F_VAR(MonsterToken11, "Monster Token 11", (s.monsterTokens >> 10) & 1) \
    N100F_VAR(MonsterToken12, "Monster Token 12", (s.monsterTokens >> 11) & 1) \
    N100F_VAR(MonsterToken13, "Monster Token 13", (s.monsterTokens >> 12) & 1) \
    N100F_VAR(MonsterToken14, "Monster Token 14", (s.monsterTokens >> 13) & 1) \
    N100F_VAR(MonsterToken15, "Monster Token 15", (s.monsterTokens >> 14) & 1) \
    N100F_VAR(MonsterToken16, "Monster Token 16", (s.monsterTokens >> 15) & 1) \
    N100F_VAR(MonsterToken17, "Monster Token 17", (s.monsterTokens >> 16) & 1) \
    N100F_VAR(MonsterToken18, "Monster Token 18", (s.monsterTokens >> 17) & 1) \
    N100F_VAR(MonsterToken19, "Monster Token 19", (s.monsterTokens >> 18) & 1) \
    N100F_VAR(MonsterToken20, "Monster Token 20", (s.monsterTokens >> 19) & 1) \
    N100F_VAR(MonsterToken21, "Monster Token 21", (s.monsterTokens >> 20) & 1) \
    N100F_VAR(WarpB004, "Warp Point B4", (s.warpsOpen >> 0) & 1) \
    N100F_VAR(WarpC004, "Warp Point C4", (s.warpsOpen >> 1) & 1) \
    N100F_VAR(WarpE004, "Warp Point E4", (s.warpsOpen >> 2) & 1) \
    N100F_VAR(WarpE006, "Warp Point E6", (s.warpsOpen >> 3) & 1) \
    N100F_VAR(WarpE009, "Warp Point E9", (s.warpsOpen >> 4) & 1) \
    N100F_VAR(WarpF003, "Warp Point F3", (s.warpsOpen >> 5) & 1) \
    N100F_VAR(WarpF007, "Warp Point F7", (s.warpsOpen >> 6) & 1) \
    N100F_VAR(WarpF010, "Warp Point F10", (s.warpsOpen >> 7) & 1) \
    N100F_VAR(WarpG001, "Warp Point G1", (s.warpsOpen >> 24) & 1) \
    N100F_VAR(WarpG005, "Warp Point G5", (s.warpsOpen >> 8) & 1) \
    N100F_VAR(WarpG008, "Warp Point G8", (s.warpsOpen >> 9) & 1) \
    N100F_VAR(WarpH001, "Warp Point H1", (s.warpsOpen >> 10) & 1) \
    N100F_VAR(WarpI003, "Warp Point I3", (s.warpsOpen >> 11) & 1) \
    N100F_VAR(WarpI006, "Warp Point I6", (s.warpsOpen >> 12) & 1) \
    N100F_VAR(WarpL014, "Warp Point L14", (s.warpsOpen >> 13) & 1) \
    N100F_VAR(WarpL015, "Warp Point L15", (s.warpsOpen >> 23) & 1) \
    N100F_VAR(WarpL018, "Warp Point L18", (s.warpsOpen >> 14) & 1) \
    N100F_VAR(WarpO004, "Warp Point O4", (s.warpsOpen >> 15) & 1) \
    N100F_VAR(WarpO006, "Warp Point O6", (s.warpsOpen >> 16) & 1) \
    N100F_VAR(WarpP003, "Warp Point P3", (s.warpsOpen >> 17) & 1) \
    N100F_VAR(WarpP005, "Warp Point P5", (s.warpsOpen >> 18) & 1) \
    N100F_VAR(WarpR003, "Warp Point R3", (s.warpsOpen >> 19) & 1) \
    N100F_VAR(WarpS003, "Warp Point S3", (s.warpsOpen >> 20) & 1) \
    N100F_VAR(WarpW022, "Warp Point W22", (s.warpsOpen >> 21) & 1) \
    N100F_VAR(WarpW026, "Warp Point W26", (s.warpsOpen >> 22) & 1) \
    N100F_VAR(LightningBoltStun, "Lightning bolt stun", (s.specials >> 14) & 1) \
    N100F_VAR(DefeatedMastermind, "Defeated Mastermind", s.mastermindDefeated) \
    N100F_VAR(WarpH003, "Warp Point H3", (s.warpsOpen >> 25) & 1) \
    N100F_VAR(AllSnacksBonusOpen, "AllSnacksBonus open", s.allSnackAreas) \
    N100F_VAR(Cinematic1, "Cinematic 1 Unlocked", s.allMovies || ((s.cinematics >> 1) & 1)) \
    N100F_VAR(Cinematic2, "Cinematic 2 Unlocked", s.allMovies || ((s.cinematics >> 2) & 1)) \
    N100F_VAR(Cinematic3, "Cinematic 3 Unlocked", s.allMovies || ((s.cinematics >> 3) & 1)) \
    N100F_VAR(Cinematic4, "Cinematic 4 Unlocked", s.allMovies || ((s.cinematics >> 4) & 1)) \
    N100F_VAR(Cinematic5, "Cinematic 5 Unlocked", s.allMovies || ((s.cinematics >> 5) & 1)) \
    N100F_VAR(Cinematic6, "Cinematic 6 Unlocked", s.allMovies || ((s.cinematics >> 6) & 1)) \
    N100F_VAR(Cinematic7, "Cinematic 7 Unlocked", s.allMovies || ((s.cinematics >> 7) & 1)) \
    N100F_VAR(Cinematic8, "Cinematic 8 Unlocked", s.allMovies || ((s.cinematics >> 8) & 1)) \
    N100F_VAR(Cinematic9, "Cinematic 9 Unlocked", s.allMovies || ((s.cinematics >> 9) & 1)) \
    N100F_VAR(Cinematic10, "Cinematic 10 Unlocked", s.allMovies || ((s.cinematics >> 10) & 1)) \
    N100F_VAR(Cinematic11, "Cinematic 11 Unlocked", s.mastermindDefeated) \
    N100F_VAR(Cinematic12, "Cinematic 12 Unlocked", s.allMovies || ((s.cinematics >> 12) & 1)) \
    N100F_VAR(Cinematic13, "Cinematic 13 Unlocked", s.allMovies || ((s.cinematics >> 13) & 1)) \
    N100F_VAR(Cinematic14, "Cinematic 14 Unlocked", s.allMovies || ((s.cinematics >> 14) & 1))

#endif
