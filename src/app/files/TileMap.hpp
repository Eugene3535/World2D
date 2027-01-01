#pragma once

#include <list>
#include <string>
#include <variant>
#include <vector>
#include <filesystem>

#include <cglm/struct/ivec2.h>

#include "files/StbImage.hpp"


class TileMap final
{
public:
    struct Tileset
    {
        std::string fileName;
        StbImage    source;
        uint32_t    columns;
        uint32_t    rows;
        uint32_t    tileCount;
        uint32_t    firstGID;
    };

    struct Layer
    {
        std::string           name;
        const Tileset*        tileset;
        std::vector<uint32_t> tiles;
    };

    struct Object
    {
        struct Property
        {
            std::string                                 name;
            std::variant<bool, int, float, std::string> value;
        };

        std::string name;
        std::string type;
        ivec2s      position;
        ivec2s      size;

        std::vector<Property> properties;
    };

    struct Data
    {
        std::string         name;
        std::list<Layer>    layers;
        std::list<Tileset>  tilesets;
        std::vector<Object> objects;
        ivec2s              mapSize;
        ivec2s              tileSize;
    };

    std::unique_ptr<Data> loadFromFile(const std::filesystem::path& filePath) noexcept;

private:
    bool                  loadTilesets(const void* rootNode, Data* data) noexcept;
    bool                  loadTileLayers(const void* rootNode, Data* data) noexcept;
    bool                  loadObjects(const void* rootNode, Data* data) noexcept;
    std::vector<uint32_t> parseCSV(const void* node) noexcept;
};