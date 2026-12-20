#ifndef ZPLAYERCONTAINER_H
#define ZPLAYERCONTAINER_H

#include "xDebug.h"
#include "xEnt.h"

struct zPlayer;

#if RAT
#define MAX_PLAYERS_PER_SCENE 4
#else
#define MAX_PLAYERS_PER_SCENE 2
#endif

class zPlayerContainer
{
public:
#if RAT
    zPlayerContainer()
    {
        empty();
    }
#else
    zPlayerContainer();
#endif

    zPlayer* operator[](S32 index)
    {
#if RAT
        xASSERT_L(23, index >= 0 && index < numPlayers);
#endif
#if RAT && ALLGAMES_SUPPORT
        // ADDED (evilengine, --allgames): Rise of the Underminer's code always has two players and asks for the
        // second (CURPLAYERS[1]); with one player here, that's the one player, not an empty slot
        if (index >= numPlayers && numPlayers > 0) {
            index = numPlayers - 1;
        }
#endif
#line 32
        return playerArray[index];
    }

#if RAT
    S32 size() { return numPlayers; }

    void empty()
    {
        numPlayers = 0;
    }
#else
    S32 size() { return 2; }
#endif
#if ROTU
    zPlayer* GetMrI() { return playerArray[0]; }
    zPlayer* GetFrozone() { return playerArray[1]; }
#elif ALLGAMES_SUPPORT
    // ADDED (evilengine, --allgames): for Rise of the Underminer's NPCs, which look for its two players. The scene's
    // Rise of the Underminer Mr. Incredible or Frozone if it has one, otherwise the first player (Frozone: the second
    // player when there is one). Defined in allgames/zAllGames.cpp.
    zPlayer* GetMrI();
    zPlayer* GetFrozone();
    // The players in a new order (the same players), each told its new index: the party's leader goes first
    void AllGamesReorder(zPlayer* const* order, S32 count);
#endif
#line 49

    bool IsPlayer(xEnt* ptr);

#if RAT
    void PushBack(zPlayer* player)
    {
        xASSERT_FMT_L(39, numPlayers < MAX_PLAYERS_PER_SCENE, "You can only have %i players in the scene and you are trying to add more", MAX_PLAYERS_PER_SCENE);
        playerArray[numPlayers] = player;
        numPlayers++;
    }
#endif

private:
    zPlayer* playerArray[MAX_PLAYERS_PER_SCENE];
#if RAT
    S32 numPlayers;
#endif
};

#endif
#line 69
