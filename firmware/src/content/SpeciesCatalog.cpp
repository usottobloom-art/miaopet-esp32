#include "SpeciesCatalog.h"

namespace FullGame {

namespace {

#define SPECIES(ID, STAGE, FAMILY, NAME) \
  {ID, PetStage::STAGE, FAMILY, NAME}

}  // namespace

// Original clean-room roster for the public MiaoPet edition. Each of the six
// families has one creature per stage, keeping the route graph readable on a
// small handheld while still exercising every evolution and fusion rule.
const SpeciesDefinition SPECIES_CATALOG[SPECIES_COUNT] = {
    SPECIES(0, BabyI, 0, "火种"),
    SPECIES(1, BabyII, 0, "炽芽"),
    SPECIES(2, Rookie, 0, "赤尾兽"),
    SPECIES(3, Champion, 0, "焰角兽"),
    SPECIES(4, Ultimate, 0, "熔甲兽"),
    SPECIES(5, Mega, 0, "烈曜兽"),
    SPECIES(6, MegaPlus, 0, "赤曜王"),
    SPECIES(7, BabyI, 1, "苔种"),
    SPECIES(8, BabyII, 1, "芽团"),
    SPECIES(9, Rookie, 1, "甲芽兽"),
    SPECIES(10, Champion, 1, "林角兽"),
    SPECIES(11, Ultimate, 1, "森铠兽"),
    SPECIES(12, Mega, 1, "苍木兽"),
    SPECIES(13, MegaPlus, 1, "古森王"),
    SPECIES(14, BabyI, 2, "泡种"),
    SPECIES(15, BabyII, 2, "潮团"),
    SPECIES(16, Rookie, 2, "鳍波兽"),
    SPECIES(17, Champion, 2, "潮牙兽"),
    SPECIES(18, Ultimate, 2, "渊鳞兽"),
    SPECIES(19, Mega, 2, "海巡兽"),
    SPECIES(20, MegaPlus, 2, "蓝渊王"),
    SPECIES(21, BabyI, 3, "影种"),
    SPECIES(22, BabyII, 3, "夜团"),
    SPECIES(23, Rookie, 3, "月耳兽"),
    SPECIES(24, Champion, 3, "暮牙兽"),
    SPECIES(25, Ultimate, 3, "暗翼兽"),
    SPECIES(26, Mega, 3, "夜巡兽"),
    SPECIES(27, MegaPlus, 3, "星蚀王"),
    SPECIES(28, BabyI, 4, "羽种"),
    SPECIES(29, BabyII, 4, "风团"),
    SPECIES(30, Rookie, 4, "云翼兽"),
    SPECIES(31, Champion, 4, "雷羽兽"),
    SPECIES(32, Ultimate, 4, "岚冠兽"),
    SPECIES(33, Mega, 4, "天巡兽"),
    SPECIES(34, MegaPlus, 4, "苍穹王"),
    SPECIES(35, BabyI, 5, "核种"),
    SPECIES(36, BabyII, 5, "齿团"),
    SPECIES(37, Rookie, 5, "铜轮兽"),
    SPECIES(38, Champion, 5, "钢爪兽"),
    SPECIES(39, Ultimate, 5, "重甲兽"),
    SPECIES(40, Mega, 5, "晶核兽"),
    SPECIES(41, MegaPlus, 5, "星舰王"),
};

#undef SPECIES

static_assert(sizeof(SPECIES_CATALOG) / sizeof(SPECIES_CATALOG[0]) ==
                  SPECIES_COUNT,
              "Species catalog size must remain stable");

const SpeciesDefinition *speciesById(SpeciesId id) {
  return id < SPECIES_COUNT ? &SPECIES_CATALOG[id] : nullptr;
}

bool isValidSpeciesId(SpeciesId id) { return id < SPECIES_COUNT; }

uint8_t familyForSpeciesId(SpeciesId id) {
  return id < SPECIES_COUNT ? static_cast<uint8_t>(id / STAGE_COUNT)
                            : UINT8_MAX;
}

const char *stageNameZh(PetStage stage) {
  switch (stage) {
    case PetStage::BabyI: return "幼年I";
    case PetStage::BabyII: return "幼年II";
    case PetStage::Rookie: return "成长期";
    case PetStage::Champion: return "成熟期";
    case PetStage::Ultimate: return "完全体";
    case PetStage::Mega: return "究极体";
    case PetStage::MegaPlus: return "融合体";
  }
  return "未知";
}

}  // namespace FullGame
