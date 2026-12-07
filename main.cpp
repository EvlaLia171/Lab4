#include "GameController.h"
#include <clocale>

int main() {
    setlocale(LC_ALL, "Russian");
    GameController controller;
    controller.runLoggingScenarios(); //НОВОЕ: запуск демонстрационных сценариев лаб 4
    controller.runConsoleLoop();
    return 0;
}
