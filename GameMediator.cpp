#include "GameMediator.h"
#include <sstream>
#include <memory>

GameMediator::GameMediator(Base& base, TerrainMap& map, std::shared_ptr<ILogger> logger)
    : base_(base), map_(map), logger_(std::move(logger)) { //НОВОЕ: сохраняем логгер и пробрасываем в базу и карту
    base_.setLogger(logger_);
    map_.setLogger(logger_);
}

bool GameMediator::isCellOccupied(int x, int y) const {
    if (x == base_.getX() && y == base_.getY()) return true;
    for (const auto& u : base_.getUnits()) {
        if (u->getX() == x && u->getY() == y) return true;
    }
    for (const auto& b : base_.getBuildings()) {
        if (b.x == x && b.y == y) return true;
    }
    return false;
}

bool GameMediator::parseUnitType(const std::string& typeStr, UnitType& outType) const {
    if (typeStr == "infantry") { outType = UnitType::Infantry; return true; }
    if (typeStr == "archer")   { outType = UnitType::Archer;   return true; }
    if (typeStr == "mage")     { outType = UnitType::Mage;     return true; }
    if (typeStr == "flying")   { outType = UnitType::FlyingUnit; return true; }
    return false;
}

std::string GameMediator::unitTypeToString(UnitType type) const {
    switch (type) {
        case UnitType::Infantry:   return "infantry";
        case UnitType::Archer:     return "archer";
        case UnitType::Mage:       return "mage";
        case UnitType::FlyingUnit: return "flying";
    }
    return "unknown";
}

std::string GameMediator::createUnit(const std::string& typeStr, int x, int y) {
    UnitType type;
    if (!parseUnitType(typeStr, type)) {
        if (logger_) logger_->log(LogEvent("ERROR", "BASE", "неизвестный тип юнита: " + typeStr)); //НОВОЕ: логирование ошибки
        return "[Ошибка] Неизвестный тип юнита: " + typeStr;
    }
    if (!map_.isValidCoord(x, y)) {
        if (logger_) logger_->log(LogEvent("WARNING", "BASE", "попытка создания юнита вне границ поля")); //НОВОЕ: логирование отказа
        return "[Ошибка] Координаты (" + std::to_string(x) + "," + std::to_string(y) + ") вне поля.";
    }
    if (isCellOccupied(x, y)) {
        if (logger_) logger_->log(LogEvent("WARNING", "BASE", "клетка (" + std::to_string(x) + "," + std::to_string(y) + ") занята")); //НОВОЕ: логирование отказа
        return "[Ошибка] Клетка (" + std::to_string(x) + "," + std::to_string(y) + ") уже занята.";
    }
    std::unique_ptr<TerrainProxy> proxy(map_.getTerrainAt(x, y));
    if (proxy && !proxy->isPassable(type)) {
        if (logger_) logger_->log(LogEvent("WARNING", "ENV", "непроходимый ландшафт для создания юнита (" + typeStr + ")")); //НОВОЕ: логирование отказа
        return "[Ошибка] Ландшафт на (" + std::to_string(x) + "," + std::to_string(y) + ") непроходим для этого юнита.";
    }
    if (base_.getUnitCount() >= base_.getMaxUnits()) {
        if (logger_) logger_->log(LogEvent("WARNING", "BASE", "превышен лимит юнитов на базе")); //НОВОЕ: логирование отказа
        return "[Ошибка] Достигнут лимит юнитов на базе.";
    }

    int cost = UnitTypeInfo::getInfo(type)->cost;
    if (!base_.spendResources(cost)) {
        if (logger_) logger_->log(LogEvent("WARNING", "BASE", "недостаточно ресурсов для найма (" + typeStr + ")")); //НОВОЕ: логирование отказа
        return "[Ошибка] Недостаточно ресурсов (нужно " + std::to_string(cost) + ", есть " + std::to_string(base_.getResources()) + ").";
    }

    auto unit = base_.createUnit(type, x, y);
    if (!unit) {
        base_.addResources(cost);
        return "[Ошибка] Не удалось создать юнита.";
    }
    return "[Успех] Создан юнит ID=" + std::to_string(unit->getId()) + " (" + typeStr + ") на (" + std::to_string(x) + "," + std::to_string(y) + "). Списано ресурсов: " + std::to_string(cost);
}

std::string GameMediator::moveUnit(int unitId, int x, int y) {
    auto unit = base_.findUnit(unitId);
    if (!unit) {
        if (logger_) logger_->log(LogEvent("ERROR", "UNIT", "перемещение несуществующего юнита id=" + std::to_string(unitId))); //НОВОЕ: логирование ошибки
        return "[Ошибка] Юнит с ID=" + std::to_string(unitId) + " не найден.";
    }
    if (!map_.isValidCoord(x, y)) return "[Ошибка] Координаты вне границ поля.";
    if (isCellOccupied(x, y)) return "[Ошибка] Целевая клетка (" + std::to_string(x) + "," + std::to_string(y) + ") уже занята.";

    std::unique_ptr<TerrainProxy> proxy(map_.getTerrainAt(x, y));
    double speedMod = 1.0;
    if (proxy) {
        if (!proxy->isPassable(unit->getType())) {
            //НОВОЕ: логирование блокировки перемещения ландшафтом
            if (logger_) {
                std::ostringstream oss;
                oss << *unit << " не может пройти на (" << x << "," << y << ") из-за ландшафта";
                logger_->log(LogEvent("WARNING", "ENV", oss.str()));
            }
            return "[Ошибка] Клетка (" + std::to_string(x) + "," + std::to_string(y) + ") непроходима для юнита ID=" + std::to_string(unitId) + ".";
        }
        speedMod = proxy->getSpeedModifier(unit->getType());
    }

    unit->move(x, y);
    //НОВОЕ: логирование успешного перемещения юнита
    if (logger_) {
        std::ostringstream oss;
        oss << *unit << " переместился на (" << x << "," << y << "), скорость x" << speedMod;
        logger_->log(LogEvent("INFO", "UNIT", oss.str()));
    }

    std::ostringstream oss;
    oss << "[Успех] Юнит ID=" << unitId << " перемещён на (" << x << "," << y << "), множитель скорости=" << speedMod << ".";

    if (auto obj = map_.getNeutralObjectAt(x, y)) {
        oss << " Взаимодействие с объектом на клетке!";
        obj->interact(*unit);
        if (std::dynamic_pointer_cast<TreasureChest>(obj)) {
            base_.addResources(50);
            oss << " (+50 ресурсов базе)";
        }
    }
    return oss.str();
}

std::string GameMediator::attackUnit(int attackerId, int targetId) {
    if (attackerId == targetId) return "[Ошибка] Юнит не может атаковать сам себя.";
    auto attacker = base_.findUnit(attackerId);
    auto target = base_.findUnit(targetId);
    if (!attacker || !target) {
        if (logger_) logger_->log(LogEvent("ERROR", "COMBAT", "участник боя не найден")); //НОВОЕ: логирование ошибки боя
        return "[Ошибка] Один из юнитов не найден.";
    }

    std::unique_ptr<TerrainProxy> proxy(map_.getTerrainAt(target->getX(), target->getY()));
    int terrainDef = proxy ? static_cast<int>(proxy->getDefenseBonus(target->getType())) : 0;
    int rawDamage = std::max(0, attacker->getAttackValue() - terrainDef);

    //НОВОЕ: логирование факта атаки в боевом журнале
    if (logger_) {
        std::ostringstream oss;
        oss << *attacker << " атакует " << *target << " (базовый урон=" << rawDamage << ", бонус местности=" << terrainDef << ")";
        logger_->log(LogEvent("INFO", "COMBAT", oss.str()));
    }

    target->takeDamage(rawDamage);

    if (target->getHealth().isZero()) {
        return "[Успех] Юнит ID=" + std::to_string(attackerId) + " атаковал и уничтожил юнита ID=" + std::to_string(targetId) + "!";
    }
    return "[Успех] Юнит ID=" + std::to_string(attackerId) + " нанёс урон юниту ID=" + std::to_string(targetId) +
           ". Осталось HP: " + std::to_string(target->getHealth().getValue());
}

std::string GameMediator::collectResource(int unitId, int buildingId) {
    auto unit = base_.findUnit(unitId);
    if (!unit) return "[Ошибка] Юнит ID=" + std::to_string(unitId) + " не найден.";
    Building* b = base_.findBuilding(buildingId);
    if (!b) return "[Ошибка] Здание ID=" + std::to_string(buildingId) + " не найдено.";

    int gathered = (b->storedResources > 0) ? b->storedResources : 30;
    b->storedResources = 0;
    base_.addResources(gathered);

    //НОВОЕ: логирование сбора ресурсов юнитом
    if (logger_) {
        std::ostringstream oss;
        oss << *unit << " собрал " << gathered << " ресурсов из здания id=" << buildingId;
        logger_->log(LogEvent("INFO", "UNIT", oss.str()));
    }

    return "[Успех] Юнит ID=" + std::to_string(unitId) + " собрал " + std::to_string(gathered) +
           " ресурсов из здания ID=" + std::to_string(buildingId) + ". Ресурсы базы: " + std::to_string(base_.getResources());
}

std::string GameMediator::healUnit(int healerId, int targetId) {
    auto healer = base_.findUnit(healerId);
    auto target = base_.findUnit(targetId);
    if (!healer || !target) return "[Ошибка] Юнит не найден.";
    if (healer->getType() != UnitType::Mage) {
        if (logger_) logger_->log(LogEvent("WARNING", "COMBAT", "попытка лечения юнитом не-магом id=" + std::to_string(healerId))); //НОВОЕ: логирование отказа
        return "[Ошибка] Лечить может только маг (mage).";
    }
    int before = target->getHealth().getValue();
    target->heal(25);
    int after = target->getHealth().getValue();

    //НОВОЕ: логирование применения лечения в бою
    if (logger_) {
        std::ostringstream oss;
        oss << *healer << " исцелил " << *target << " (" << before << " -> " << after << " hp)";
        logger_->log(LogEvent("INFO", "COMBAT", oss.str()));
    }

    return "[Успех] Маг ID=" + std::to_string(healerId) + " вылечил юнита ID=" + std::to_string(targetId) +
           " (" + std::to_string(before) + " -> " + std::to_string(after) + " HP).";
}

std::string GameMediator::buildBuilding(const std::string& buildingType, int x, int y) {
    if (buildingType != "barracks" && buildingType != "mine" && buildingType != "hospital") {
        return "[Ошибка] Неизвестный тип здания: " + buildingType;
    }
    if (!map_.isValidCoord(x, y)) return "[Ошибка] Координаты вне поля.";
    if (isCellOccupied(x, y)) return "[Ошибка] Клетка (" + std::to_string(x) + "," + std::to_string(y) + ") уже занята.";

    int cost = 100;
    if (!base_.spendResources(cost)) {
        return "[Ошибка] Недостаточно ресурсов для постройки (нужно 100).";
    }

    Building* b = base_.addBuilding(buildingType, x, y);
    return "[Успех] Построено здание '" + buildingType + "' ID=" + std::to_string(b->id) +
           " на (" + std::to_string(x) + "," + std::to_string(y) + ").";
}

std::string GameMediator::researchUpgrade(const std::string& upgradeName) {
    if (upgradeName != "attack_upgrade" && upgradeName != "armor_upgrade") {
        return "[Ошибка] Неизвестное исследование: " + upgradeName;
    }
    if (base_.hasResearch(upgradeName)) {
        return "[Ошибка] Исследование '" + upgradeName + "' уже изучено (повторное усиление запрещено).";
    }
    int cost = 80;
    if (!base_.spendResources(cost)) {
        return "[Ошибка] Недостаточно ресурсов для исследования (нужно 80).";
    }

    base_.addResearch(upgradeName);
    if (upgradeName == "attack_upgrade") {
        for (const auto& u : base_.getUnits()) {
            u->boostAttack(5);
        }
    }
    return "[Успех] Исследование '" + upgradeName + "' завершено! Все юниты получили бонус.";
}

std::string GameMediator::distributeResources(const std::string& resourceType, int buildingId, int amount) {
    if (amount <= 0) return "[Ошибка] Количество ресурсов должно быть положительным.";
    Building* b = base_.findBuilding(buildingId);
    if (!b) return "[Ошибка] Здание ID=" + std::to_string(buildingId) + " не найдено.";
    if (!base_.spendResources(amount)) {
        return "[Ошибка] На базе недостаточно ресурсов для распределения.";
    }
    b->storedResources += amount;

    //НОВОЕ: логирование распределения ресурсов по зданиям
    if (logger_) {
        std::ostringstream oss;
        oss << "распределено " << amount << " ед. (" << resourceType << ") в здание id=" << buildingId;
        logger_->log(LogEvent("INFO", "BASE", oss.str()));
    }

    return "[Успех] Распределено " + std::to_string(amount) + " ед. (" + resourceType + ") в здание ID=" +
           std::to_string(buildingId) + " (" + b->type + ").";
}

std::string GameMediator::produceUnitFromBuilding(const std::string& unitTypeStr, int buildingId) {
    Building* b = base_.findBuilding(buildingId);
    if (!b) return "[Ошибка] Здание ID=" + std::to_string(buildingId) + " не найдено.";
    if (b->type != "barracks") return "[Ошибка] Производить юнитов можно только в казарме (barracks).";

    const int dx[] = {1, -1, 0, 0};
    const int dy[] = {0, 0, 1, -1};
    for (int i = 0; i < 4; ++i) {
        int nx = b->x + dx[i];
        int ny = b->y + dy[i];
        if (map_.isValidCoord(nx, ny) && !isCellOccupied(nx, ny)) {
            return createUnit(unitTypeStr, nx, ny);
        }
    }
    return "[Ошибка] Нет свободной соседней клетки рядом со зданием ID=" + std::to_string(buildingId) + ".";
}

std::string GameMediator::getStats(const std::string& filter) const {
    std::ostringstream oss;
    oss << "=== СТАТИСТИКА ИГРЫ ===\n";
    if (filter == "all" || filter == "resources") {
        oss << "Ресурсы базы: " << base_.getResources()
            << " | Юнитов: " << base_.getUnitCount() << "/" << base_.getMaxUnits()
            << " | Потери: " << base_.getDestroyedCount() << "\n";
        oss << "Исследования: ";
        if (base_.getResearches().empty()) oss << "нет";
        for (const auto& r : base_.getResearches()) oss << r << " ";
        oss << "\n";
    }
    if (filter == "all" || filter == "units") {
        oss << "Живые юниты:\n";
        if (base_.getUnits().empty()) oss << "  (нет)\n";
        for (const auto& u : base_.getUnits()) {
            oss << "  ID=" << u->getId() << " [" << unitTypeToString(u->getType()) << "]"
                << " pos=(" << u->getX() << "," << u->getY() << ")"
                << " HP=" << u->getHealth().getValue() << "/" << u->getMaxHealth()
                << " ATK=" << u->getAttackValue()
                << " ARM=" << u->getArmor().getValue() << "\n";
        }
    }
    if (filter == "all" || filter == "buildings") {
        oss << "Здания:\n";
        if (base_.getBuildings().empty()) oss << "  (нет)\n";
        for (const auto& b : base_.getBuildings()) {
            oss << "  ID=" << b.id << " [" << b.type << "]"
                << " pos=(" << b.x << "," << b.y << ")"
                << " запас=" << b.storedResources << "\n";
        }
    }
    return oss.str();
}
