#ifndef DW_SKOTTIE_SINGLETON_H
#define DW_SKOTTIE_SINGLETON_H

#include <mutex>
#include <iostream>
#include <unordered_map>
#include "json11.hpp"
#include <include/private/base/SkDebug.h>

class DwSkottieSingleton {

public:
    static DwSkottieSingleton& getInstance()

    {
        static DwSkottieSingleton instance; // Guaranteed to be destroyed.


        // Instantiated on first use.


        return instance;
    }
    void addImgPaths(const std::string& refId, const std::string& path) {
        imagePaths[refId] = path;
    }

    void clearImgPaths() {
        imagePaths.clear();
    }
    const std::unordered_map<std::string, std::string>& getImgPaths() {
        return this->imagePaths;
    }

    void initImgList(const std::string& newImgJson) {
        clearImgPaths();
        std::string err;
        const auto json = json11::Json::parse(newImgJson, err);
        if (!err.empty()) {
            SkDEBUGF("parse JSON error \n ");
            return;
        }
        if (!json.is_array()) {
           SkDEBUGF("JSON value is not an array\n ");
           return;
        }
        int count = 0;
        for (const auto& value : json.array_items()) {
                std::string s = "image_" + std::to_string(count++);
                addImgPaths(s, value.string_value());
        }
    }


private:
    DwSkottieSingleton() = default;
    ~DwSkottieSingleton() = default;

    std::unordered_map<std::string, std::string> imagePaths;

    DwSkottieSingleton(const DwSkottieSingleton&) = delete;
    DwSkottieSingleton& operator=(const DwSkottieSingleton&) = delete;
};
#endif // !DW_SKOTTIE_SINGLETON_H
