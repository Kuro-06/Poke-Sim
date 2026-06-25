#pragma once
#include "Pokemon.hpp"
#include "Move.hpp"

class BattleEngine {
public:
    void startBattle(Pokemon& p1, Pokemon& p2);
private:
    Move& getPlayerMoveChoice(Pokemon& pokemon);
    void executeAttack(Pokemon& attacker, Pokemon& defender, Move& move);
    
    void applyStatusMove(Pokemon& attacker, Pokemon& defender, Move& move);
    void printDamageResult(Pokemon& defender, int damage, double effectiveness, bool isCritical);
};