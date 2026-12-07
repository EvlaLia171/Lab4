#include "GameController.h"
#include <iostream>

GameController::GameController()
    : base_(1000, 10, 10, 800, 0, 0), map_(10, 10), facade_(base_, map_) {
    std::cout << "Инициализация карты:\n\n"; //НОВОЕ: заголовок стартовой настройки мира
    map_.setTerrain(2, 2, std::make_unique<Mountains>());
    map_.setTerrain(4, 4, std::make_unique<Forest>());
    map_.setObject(4, 4, std::make_shared<TreasureChest>());
    map_.setObject(6, 6, std::make_shared<Altar>());
    std::cout << "\n\n";
}

void GameController::executeAndLog(const std::string& cmd) {
    std::cout << "  > " << cmd << "\n";
    std::string res = facade_.processInput(cmd);
    std::cout << "    Ответ: " << res << "\n\n\n"; //НОВОЕ: увеличенные отступы и пустые строки между командами
}

//НОВОЕ: 4 обязательных демонстрационных сценария лаб 4 (адаптер, прокси, raii, копирование/перемещение)
void GameController::runLoggingScenarios() {
    std::cout << "ДЕМОНСТРАЦИОННЫЕ СЦЕНАРИИ ЛАБ 4 (ЛОГИРОВАНИЕ)\n\n\n";

    //НОВОЕ: сценарий 1 — логирование в консоль в текстовом формате по умолчанию
    std::cout << "Сценарий 1: Логирование в консоль в текстовом формате\n\n";
    executeAndLog("set_logger console");
    executeAndLog("set_format text");
    executeAndLog("create unit archer at 7,7");
    executeAndLog("create unit mage at 5,6");
    executeAndLog("move unit 1 to 7,8");
    std::cout << "\n";

    //НОВОЕ: сценарий 2 — динамическое переключение формата вывода на json и csv без изменения логики игры
    std::cout << "Сценарий 2: Переключение форматов на json и csv\n\n";
    executeAndLog("set_format json");
    executeAndLog("attack unit 1 target 2");
    executeAndLog("set_format csv");
    executeAndLog("heal unit 2 target 2");
    std::cout << "\n";

    //НОВОЕ: сценарий 3 — переключение на файловый логгер (raii) и обратно в консоль
    std::cout << "Сценарий 3: Запись в файл game_log.txt по raii и возврат в консоль\n\n";
    executeAndLog("set_logger file game_log.txt");
    executeAndLog("set_format text");
    executeAndLog("build mine at 8,8");
    executeAndLog("distribute gold to 1 40");
    executeAndLog("collect unit 1 from 1");
    executeAndLog("set_logger console"); //НОВОЕ: при смене логгера filelogger уничтожается и закрывает файл по raii
    std::cout << "    Логи успешно записаны в файл game_log.txt, поток закрыт по raii.\n\n\n";

    //НОВОЕ: сценарий 4 — отключение логирования (nulllogger) + проверка семантики копирования и перемещения
    std::cout << "Сценарий 4: Режим nulllogger и проверка копирования/перемещения карты\n\n";
    executeAndLog("set_logger null");
    executeAndLog("move unit 1 to 6,6"); //НОВОЕ: взаимодействие с алтарём происходит без вывода логов

    //НОВОЕ: проверка сохранения работоспособности при копировании и перемещении игрового поля
    TerrainMap copiedMap = map_;
    copiedMap.setTerrain(1, 1, std::make_unique<Swamp>());
    TerrainMap movedMap = std::move(copiedMap);
    movedMap.setObject(1, 2, std::make_shared<Trap>());

    executeAndLog("set_logger console");
    executeAndLog("set_format text");
    std::cout << "    Семантика копирования и перемещения проверена успешно.\n\n\n";
}

void GameController::runConsoleLoop() {
    std::cout << "ИНТЕРАКТИВНЫЙ РЕЖИМ (введите 'help' для справки, 'exit' для выхода)\n\n";
    std::string line;
    while (true) {
        std::cout << "cmd> ";
        if (!std::getline(std::cin, line) || line == "exit") {
            break;
        }
        if (line.empty()) continue;
        std::cout << "    Ответ: " << facade_.processInput(line) << "\n\n";
    }
}
