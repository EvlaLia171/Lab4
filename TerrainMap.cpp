#include "TerrainMap.h"
#include <sstream> //НОВОЕ: для формирования сообщений лога через ostringstream

TerrainMap::TerrainMap(int w, int h) : width_(w), height_(h), logger_(nullptr) { //НОВОЕ: инициализация логгера
    map_.resize(h);
    for (int i = 0; i < h; i++) map_[i].resize(w);
}

//НОВОЕ: установка логгера для карты
void TerrainMap::setLogger(std::shared_ptr<ILogger> logger) {
    logger_ = std::move(logger);
}

TerrainMap::TerrainMap(const TerrainMap& other)
    : width_(other.width_), height_(other.height_), logger_(other.logger_) { //НОВОЕ: перенос указателя на логгер при копировании
    map_.resize(height_);
    for (int i = 0; i < height_; i++) {
        map_[i].resize(width_);
        for (int j = 0; j < width_; j++) {
            if (other.map_[i][j].terrain) {
                map_[i][j].terrain = other.map_[i][j].terrain->clone();
            }
            map_[i][j].object = other.map_[i][j].object;
        }
    }
}

TerrainMap& TerrainMap::operator=(const TerrainMap& other) {
    if (this != &other) {
        TerrainMap temp(other);
        std::swap(width_, temp.width_);
        std::swap(height_, temp.height_);
        std::swap(map_, temp.map_);
        std::swap(logger_, temp.logger_); //НОВОЕ: обмен указателями на логгер при присваивании
    }
    return *this;
}

TerrainMap::TerrainMap(TerrainMap&& other) noexcept
    : width_(other.width_), height_(other.height_), map_(std::move(other.map_)), logger_(std::move(other.logger_)) { //НОВОЕ: перемещение логгера
    other.width_ = 0;
    other.height_ = 0;
}

TerrainMap& TerrainMap::operator=(TerrainMap&& other) noexcept {
    if (this != &other) {
        width_ = other.width_;
        height_ = other.height_;
        map_ = std::move(other.map_);
        logger_ = std::move(other.logger_); //НОВОЕ: перемещение логгера при присваивании
        other.width_ = 0;
        other.height_ = 0;
    }
    return *this;
}

void TerrainMap::setTerrain(int x, int y, std::unique_ptr<Terrain> t) {
    if (x >= 0 && x < width_ && y >= 0 && y < height_) {
        map_[y][x].terrain = std::move(t);
        //НОВОЕ: логирование установки ландшафта на клетку карты
        if (logger_) {
            std::ostringstream oss;
            oss << "установлен ландшафт на клетке (" << x << "," << y << ")";
            logger_->log(LogEvent("INFO", "ENV", oss.str()));
        }
    }
}

void TerrainMap::setObject(int x, int y, std::shared_ptr<NeutralObject> obj) {
    if (x >= 0 && x < width_ && y >= 0 && y < height_) {
        map_[y][x].object = obj;
        //НОВОЕ: логирование размещения нейтрального объекта на карте
        if (logger_ && obj) {
            std::ostringstream oss;
            oss << "размещён объект " << *obj << " на клетке (" << x << "," << y << ")";
            logger_->log(LogEvent("INFO", "ENV", oss.str()));
        }
    }
}

TerrainProxy* TerrainMap::getTerrainAt(int x, int y) const {
    if (x >= 0 && x < width_ && y >= 0 && y < height_ && map_[y][x].terrain) return new TerrainProxy(map_[y][x].terrain.get());
    return nullptr;
}

std::shared_ptr<NeutralObject> TerrainMap::getNeutralObjectAt(int x, int y) const {
    if (x >= 0 && x < width_ && y >= 0 && y < height_) return map_[y][x].object;
    return nullptr;
}

void TerrainMap::Iterator::advance() {
    while (y_ < map_->height_) {
        if (x_ >= map_->width_) { x_ = 0; y_++; }
        else if (map_->map_[y_][x_].terrain || map_->map_[y_][x_].object) return;
        else x_++;
    }
}
