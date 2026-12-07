#pragma once
#include <vector>
#include <string>
#include <unordered_set>
#include <memory>
#include <ostream> //НОВОЕ: подключаем ostream для перегрузки operator<<
#include "Observer.h"
#include "UnitFactory.h"
#include "ILogger.h" //НОВОЕ: подключаем интерфейс логгера

struct Building {
    int id;
    std::string type;
    int x;
    int y;
    int storedResources = 0;
};

class Base : public IObserver {
private:
    int health_;
    int maxUnits_;
    int defenseLevel_;
    int resources_;
    int x_, y_;
    std::vector<std::shared_ptr<Unit>> units_;
    std::vector<Building> buildings_;
    std::unordered_set<std::string> researches_;
    int destroyedUnitsCount_;
    int nextUnitId_;
    int nextBuildingId_;
    std::shared_ptr<ILogger> logger_; //НОВОЕ: указатель на подсистему логирования

public:
    Base(int hp, int maxU, int def, int res, int x, int y);
    void setLogger(std::shared_ptr<ILogger> logger); //НОВОЕ: установка логгера для базы и её юнитов
    void onUnitEvent(const UnitEvent& event) override;
    void takeDamage(int amount);

    std::shared_ptr<Unit> createUnit(UnitType type, int x, int y);
    void removeUnit(int unitId);
    std::shared_ptr<Unit> findUnit(int unitId) const;
    const std::vector<std::shared_ptr<Unit>>& getUnits() const;

    bool spendResources(int amount);
    int getResources() const;
    void addResources(int amount);

    Building* addBuilding(const std::string& type, int x, int y);
    Building* findBuilding(int buildingId);
    const std::vector<Building>& getBuildings() const;

    bool hasResearch(const std::string& name) const;
    bool addResearch(const std::string& name);
    const std::unordered_set<std::string>& getResearches() const;

    int getHealth() const; //НОВОЕ: геттер текущего здоровья базы для логирования
    int getUnitCount() const;
    int getMaxUnits() const;
    int getDestroyedCount() const;
    int getX() const;
    int getY() const;
};

//НОВОЕ: перегрузка оператора вывода для единообразного логирования состояния базы
std::ostream& operator<<(std::ostream& os, const Base& base);
