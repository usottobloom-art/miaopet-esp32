#pragma once

#include "../GameLogic/Digimon.h"
#include "../core/FullPetModel.h"

namespace FullGame {

// This converts the already-validated V1/V2/V3 Digimon loaded by the
// legacy reader. The legacy NVS/EEPROM bytes remain untouched.
bool migrateLegacyDigimon(const Digimon &legacy,
                          GameState &game);

}  // namespace FullGame
