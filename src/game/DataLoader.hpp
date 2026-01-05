#pragma once
#include "../core/ECS.hpp"
#include "Components.hpp"
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

class DataLoader {
public:
  // Global Aircraft Catalog
  static std::vector<AircraftStruct> aircraftCatalog;

  static void LoadCities(const std::string &path, Registry &registry) {
    std::ifstream file(path);
    if (!file.is_open()) {
      std::cerr << "Failed to open city file: " << path << '\n';
      return;
    }

    std::string line;
    std::getline(file, line); // Skip header

    while (std::getline(file, line)) {
      auto tokens = ParseCSVLine(line);
      if (tokens.size() >= 4) {
        // Formatting needs to be careful.
        // name,code,latitude,longitude
        // "Honiara International Airport",AGGH,-9.428,160.054

        std::string name = tokens[0];
        std::string code = tokens[1];
        float lat = 0.0f, lon = 0.0f;
        try {
          lat = std::stof(tokens[2]);
          lon = std::stof(tokens[3]);
        } catch (...) {
          continue;
        }

        auto entity = registry.CreateEntity();
        entity->AddComponent<CCity>(name, code, lat, lon);
      }
    }
    std::cout << "Loaded Cities.\n";
  }

  static void LoadAircrafts(const std::string &path) {
    std::ifstream file(path);
    if (!file.is_open()) {
      std::cerr << "Failed to open aircraft file: " << path << '\n';
      return;
    }

    std::string line;
    std::getline(file, line); // Skip header

    while (std::getline(file, line)) {
      auto tokens = ParseCSVLine(line);
      if (tokens.size() >= 8) {
        // Airplane Type,Class,Seats,Payloads,Range (km),FE,Speed,K $
        // "Boeing B707-320F",C,0,42,"4,800",6.30,0.79,70.000

        AircraftStruct ac;
        ac.type = tokens[0];

        try {
          ac.seats = std::stoi(tokens[2]);

          // Handle Range "4,800" -> 4800
          std::string rangeStr = tokens[4];
          RemoveChar(rangeStr, ',');
          RemoveChar(rangeStr, '"');
          ac.range = std::stof(rangeStr);

          ac.speed = std::stof(tokens[6]);

          // Price in K $ -> 70.000 -> 70000 ? or 70M?
          // Usually games like this might mean Millions?
          // "70.000" might be 70k or 70.0.
          // Given a Boeing 707 is expensive, let's assume K means thousands.
          // 70.000 K = 70,000,000? Or just 70k? 70k seems low for a plane.
          // Let's assume the CSV means Millions if K is usually 1000.
          // Wait, 70.000 could be European notation for 70000?
          // Let's just treat it as a float * 1000000 for now if it feels low?
          // Or maybe it's just a raw number. Let's parse as float.
          // 70.000 is 70.
          // Let's assume the user wants the raw value for now.
          // Wait, "K $" column name. 70.000.
          // Let's assume the game economy is scaled towards millions.
          // I will parse it as `std::stof` then multiply by 1000 if needed?
          // Let's just store the raw value * 1000.

          const std::string &costStr = tokens[7];
          ac.price = std::stof(costStr) * 1000.0; // Assume K means thousands

          aircraftCatalog.push_back(ac);
        } catch (...) {
          continue;
        }
      }
    }
    std::cout << "Loaded " << aircraftCatalog.size() << " aircraft types.\n";
  }

private:
  static void RemoveChar(std::string &s, char c) {
    auto pred = [c](char ch) { return ch == c; };
    s.erase(std::ranges::remove_if(s, pred).begin(), s.end());
  }

  static auto ParseCSVLine(const std::string &line)
      -> std::vector<std::string> {
    std::vector<std::string> result;
    std::string cell;
    bool inQuotes = false;

    for (char c : line) {
      if (c == '"') {
        inQuotes = !inQuotes;
      } else if (c == ',' && !inQuotes) {
        result.push_back(cell);
        cell.clear();
      } else {
        cell += c;
      }
    }
    result.push_back(cell);
    return result;
  }
};

std::vector<AircraftStruct> DataLoader::aircraftCatalog;
