#include "Move.hpp"
#include "Database.hpp"

namespace pokesim {

Move::Move(MoveId id) noexcept
    : id_(id), currentPP_(getMoveSpec(id).maxPP) {}

bool Move::usePP() noexcept {
    if (currentPP_ > 0) {
        --currentPP_;
        return true;
    }
    return false;
}

void Move::restorePP() noexcept {
    currentPP_ = getMoveSpec(id_).maxPP;
}

} 
