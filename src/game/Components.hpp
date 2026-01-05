#pragma once
#include "../core/ECS.hpp"
#include <cmath>
#include <string>
#include <vector>

// Economy Component
class CEconomy : public Component {
public:
  double cash = 1000000.0; // Start with 1M

  CEconomy(double startCash = 1000000.0) : cash(startCash) {}
};

// City Component
class CCity : public Component {
public:
  std::string name;
  std::string code;
  float lat;
  float lon;

  // 3D Position on the globe
  float x, y, z;

  CCity(std::string n, std::string c, float la, float lo)
      : name(std::move(n)), code(std::move(c)), lat(la), lon(lo) {
    CalculatePosition();
  }

  void CalculatePosition(float R = 1.01f) {
    // Convert Lat/Lon to Rad
    float latRad = lat * M_PI / 180.0f;
    float lonRad = lon * M_PI / 180.0f;

    // Y-up, East-Right spherical conversion
    // x = R * cos(lat) * sin(lon)
    // y = R * sin(lat)
    // z = R * cos(lat) * cos(lon)
    x = R * std::cos(latRad) * std::sin(lonRad);
    y = R * std::sin(latRad);
    z = R * std::cos(latRad) * std::cos(lonRad);
  }
};

// Aircraft Data (Flyweight/Definition)
struct AircraftStruct {
  std::string type;
  int seats;
  float range;
  float speed;
  double price;
};

// Aircraft Component (Instance)
class CAircraft : public Component {
public:
  AircraftStruct data;
  bool is_assigned = false;

  CAircraft(AircraftStruct d) : data(std::move(d)) {}
};

// Route Component
class CRoute : public Component {
public:
  int originCityId;
  int destCityId;
  std::vector<int> assignedAircraftIds; // IDs of CAircraft entities

  CRoute(int origin, int dest) : originCityId(origin), destCityId(dest) {}
};
