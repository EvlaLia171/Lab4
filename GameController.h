#pragma once
#include <string>
#include "Base.h"
#include "TerrainMap.h"
#include "GameFacade.h"

class GameController {
private:
    Base base_;
    TerrainMap map_;
    GameFacade facade_;

    void executeAndLog(const std::string& cmd);

public:
    GameController();
    void runLoggingScenarios(); //НОВОЕ: 4 обязательных демонстрационных сценария лаб 4
    void runConsoleLoop();
};
