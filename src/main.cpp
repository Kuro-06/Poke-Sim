#include <iostream>
#include "Pokemon.hpp"
#include "BattleEngine.hpp"
#include "Database.hpp"

int main() {

    Pokemon player1 = Pokedex::getSpecies("Charizard");
    Pokemon player2 = Pokedex::getSpecies("Mewtwo");



    player1.addMove(MoveDatabase::getMove("Fly"));          
    player1.addMove(MoveDatabase::getMove("Slash"));      
    player1.addMove(MoveDatabase::getMove("Double-Edge"));   
    player1.addMove(MoveDatabase::getMove("Fire Spin"));    

    player2.addMove(MoveDatabase::getMove("Amnesia"));      
    player2.addMove(MoveDatabase::getMove("Recover"));    
    player2.addMove(MoveDatabase::getMove("Thunder Wave")); 
    player2.addMove(MoveDatabase::getMove("Hyper Beam"));  


    BattleEngine engine;
    engine.startBattle(player1, player2);

    return 0;
}