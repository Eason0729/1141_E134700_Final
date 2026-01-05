#pragma once
#include "../core/ECS.hpp"
#include "../core/Input.hpp"
#include "../core/Renderer.hpp"
#include "../core/StateMachine.hpp"
#include "../game/Components.hpp"
#include "UIElements.hpp"
#include <algorithm>
#include <cstdint>

enum class WizardStep : std::uint8_t {
  SELECT_ORIGIN,
  SELECT_DEST,
  SELECT_AIRCRAFT,
  CONFIRM
};

class RouteWizardStage : public UIStage {
public:
  Registry &registry;
  std::shared_ptr<StateMachine> stateMachine;
  std::vector<UIButton> buttons;

  WizardStep step = WizardStep::SELECT_ORIGIN;

  int selectedOriginId = -1;
  int selectedDestId = -1;
  std::vector<int> selectedAircraftIds;

  // Helper for filtered lists
  std::vector<std::pair<std::string, int>> cityList;

  // New UI components
  UITabHeader *header = nullptr;
  UIList *list = nullptr;

  RouteWizardStage(Registry &reg, const std::shared_ptr<StateMachine> &sm)
      : registry(reg), stateMachine(sm) {

    // Populate City List for selection
    for (auto &e : registry.GetEntities()) {
      if (auto city = e->GetComponent<CCity>()) {
        cityList.emplace_back(city->name, e->GetID());
      }
    }
    SetupUI();
  }

  ~RouteWizardStage() override {
    if (header)
      delete header;
    if (list)
      delete list;
  }

  void SetupUI() {
    buttons.clear();

    // Clean up old UI components
    if (header)
      delete header;
    if (list)
      delete list;

    // Determine title based on step
    std::string title;
    if (step == WizardStep::SELECT_ORIGIN)
      title = "Select Origin City";
    else if (step == WizardStep::SELECT_DEST)
      title = "Select Destination City";
    else if (step == WizardStep::SELECT_AIRCRAFT)
      title = "Assign Aircraft";
    else if (step == WizardStep::CONFIRM)
      title = "Confirm Route";

    // Create header
    header = new UITabHeader(0, 0, 800, 50, title);

    // Cancel button - positioned below header
    buttons.emplace_back(10, 60, 100, 30, "Cancel",
                         [this]() { stateMachine->PopState(); });

    if (step == WizardStep::SELECT_ORIGIN || step == WizardStep::SELECT_DEST) {
      // Build filtered city list
      std::vector<std::pair<std::string, int>> filteredCities;
      for (auto &c : cityList) {
        // Filter out already selected origin if we are selecting dest
        if (step == WizardStep::SELECT_DEST && c.second == selectedOriginId)
          continue;
        filteredCities.push_back(c);
      }

      // Create scrollable list for cities
      // List starts below cancel button, leaves space at bottom
      list = new UIList(10, 100, 750, 520, 35, 60);

      // Add cities to list
      for (auto &c : filteredCities) {
        list->AddItem(c.first, [this, id = c.second]() {
          if (step == WizardStep::SELECT_ORIGIN) {
            selectedOriginId = id;
            step = WizardStep::SELECT_DEST;
            SetupUI();
          } else {
            selectedDestId = id;
            step = WizardStep::SELECT_AIRCRAFT;
            SetupUI();
          }
        });
      }

    } else if (step == WizardStep::SELECT_AIRCRAFT) {
      auto entities = registry.GetEntities();
      bool hasAvailable = false;

      // Create scrollable list for aircraft
      list = new UIList(10, 100, 600, 520, 35, 60);

      for (auto &e : entities) {
        auto ac = e->GetComponent<CAircraft>();
        if (ac && !ac->is_assigned) {
          hasAvailable = true;
          // Check if already selected in this wizard session
          bool isSelected =
              std::ranges::find(selectedAircraftIds, e->GetID()) !=
              selectedAircraftIds.end();
          std::string label = (isSelected ? "[X] " : "[ ] ") + ac->data.type +
                              " - " + std::to_string(ac->data.seats) + " seats";

          list->AddItem(label, [this, id = e->GetID()]() {
            auto it = std::ranges::find(selectedAircraftIds, id);
            if (it != selectedAircraftIds.end()) {
              selectedAircraftIds.erase(it);
            } else {
              selectedAircraftIds.push_back(id);
            }
            SetupUI(); // Rebuild to update labels
          });
        }
      }

      if (hasAvailable) {
        buttons.emplace_back(120, 60, 100, 30, "Next >", [this]() {
          if (!selectedAircraftIds.empty()) {
            step = WizardStep::CONFIRM;
            SetupUI();
          }
        });
      }

    } else if (step == WizardStep::CONFIRM) {
      // No list needed for confirm screen
      list = nullptr;

      buttons.emplace_back(10, 150, 250, 50, "CREATE ROUTE", [this]() {
        CreateRoute();
        stateMachine->PopState();
      });
    }
  }

  void CreateRoute() {
    auto routeEnt = registry.CreateEntity();
    auto route =
        routeEnt->AddComponent<CRoute>(selectedOriginId, selectedDestId);
    route->assignedAircraftIds = selectedAircraftIds;

    // Mark aircraft as assigned
    for (int id : selectedAircraftIds) {
      // Find entity
      // Inefficient lookup here but OK for MVP
      for (auto &e : registry.GetEntities()) {
        if (e->GetID() == id) {
          if (auto ac = e->GetComponent<CAircraft>()) {
            ac->is_assigned = true;
          }
        }
      }
    }
    std::cout << "Route created\n";
  }

  void Render() override {
    int w = glutGet(GLUT_WINDOW_WIDTH);
    int h = glutGet(GLUT_WINDOW_HEIGHT);
    Renderer::SetOrtho2D(w, h);

    // Render header
    if (header) {
      header->Render();
    }

    // Show route summary on confirm screen
    if (step == WizardStep::CONFIRM) {
      std::string originName = "";
      std::string destName = "";

      for (auto &e : registry.GetEntities()) {
        if (e->GetID() == selectedOriginId) {
          if (auto city = e->GetComponent<CCity>())
            originName = city->name;
        }
        if (e->GetID() == selectedDestId) {
          if (auto city = e->GetComponent<CCity>())
            destName = city->name;
        }
      }

      Renderer::DrawString(10, 110, "Origin: " + originName);
      Renderer::DrawString(10, 130, "Destination: " + destName);
      Renderer::DrawString(
          10, 150, "Aircraft: " + std::to_string(selectedAircraftIds.size()));
    } else if (step == WizardStep::SELECT_AIRCRAFT) {
      // Check if we have available aircraft
      bool hasAvailable = false;
      for (auto &e : registry.GetEntities()) {
        auto ac = e->GetComponent<CAircraft>();
        if (ac && !ac->is_assigned) {
          hasAvailable = true;
          break;
        }
      }

      if (!hasAvailable) {
        Renderer::DrawString(10, 110, "No available aircraft!");
        Renderer::DrawString(10, 130, "Buy aircraft first from Fleet menu.");
      }
    }

    // Render list if it exists
    if (list) {
      list->Render();
    }

    // Render buttons
    for (auto &btn : buttons) {
      btn.Render();
    }
  }

  void OnMouseClick(int button, int state, int x, int y) override {
    if (state == GLUT_DOWN) {
      float sx, sy;
      InputManager::Get().GetScaledMouse(x, y, sx, sy);

      // Check list first if it exists
      if (list) {
        if (list->HandleClick(sx, sy)) {
          return;
        }
      }

      // Check buttons
      for (auto &btn : buttons) {
        if (btn.HandleClick(sx, sy))
          return;
      }
    }
  }

  void OnMouseWheel(int wheel, int direction, int x, int y) override {
    // Handle mouse wheel scrolling in list views
    if (list) {
      list->HandleMouseWheel(wheel, direction);
      glutPostRedisplay();
    }
  }
};
