#pragma once
#include "../core/ECS.hpp"
#include "../core/Input.hpp"
#include "../core/Renderer.hpp"
#include "../core/StateMachine.hpp"
#include "Components.hpp"
#include "UIElements.hpp"

class ManageRoutesStage : public UIStage {
public:
  Registry &registry;
  std::shared_ptr<StateMachine> stateMachine;
  std::vector<UIButton> buttons;

  // New UI components
  UITabHeader *header = nullptr;
  UIList *list = nullptr;

  ManageRoutesStage(Registry &reg, const std::shared_ptr<StateMachine> &sm)
      : registry(reg), stateMachine(sm) {
    SetupUI();
  }

  ~ManageRoutesStage() override {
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

    // Create header
    header = new UITabHeader(0, 0, 800, 50, "Manage Routes");

    // Back button - positioned below header
    buttons.emplace_back(10, 60, 100, 30, "Back",
                         [this]() { stateMachine->PopState(); });

    // Create scrollable list for routes
    list = new UIList(10, 100, 800, 520, 35, 60);

    auto entities = registry.GetEntities();
    bool hasRoutes = false;

    for (auto &e : entities) {
      auto route = e->GetComponent<CRoute>();
      if (route) {
        hasRoutes = true;

        // Get city names
        std::string originName = "Unknown";
        std::string destName = "Unknown";

        for (auto &cityEnt : entities) {
          if (cityEnt->GetID() == route->originCityId) {
            if (auto city = cityEnt->GetComponent<CCity>()) {
              originName = city->name;
            }
          }
          if (cityEnt->GetID() == route->destCityId) {
            if (auto city = cityEnt->GetComponent<CCity>()) {
              destName = city->name;
            }
          }
        }

        std::string routeLabel = originName;
        routeLabel += " -> ";
        routeLabel += destName;
        routeLabel += " (";
        routeLabel += std::to_string(route->assignedAircraftIds.size());
        routeLabel += " aircraft)";

        // Display route info
        int routeId = e->GetID();

        // Add remove button for this route
        list->AddItem(routeLabel, [this, routeId]() { RemoveRoute(routeId); });
      }
    }

    if (!hasRoutes) {
      // No list needed if there are no routes
      delete list;
      list = nullptr;
    }
  }

  void RemoveRoute(int routeId) {
    // Find the route and unassign aircraft
    for (auto &e : registry.GetEntities()) {
      if (e->GetID() == routeId) {
        auto route = e->GetComponent<CRoute>();
        if (route) {
          // Unassign all aircraft on this route
          for (int aircraftId : route->assignedAircraftIds) {
            for (auto &acEnt : registry.GetEntities()) {
              if (acEnt->GetID() == aircraftId) {
                if (auto ac = acEnt->GetComponent<CAircraft>()) {
                  ac->is_assigned = false;
                }
              }
            }
          }
        }
        break;
      }
    }

    // Remove the route entity
    registry.DestroyEntity(routeId);
    std::cout << "Route removed\n";

    // Refresh UI
    SetupUI();
  }

  void Render() override {
    int w = glutGet(GLUT_WINDOW_WIDTH);
    int h = glutGet(GLUT_WINDOW_HEIGHT);

    Renderer::SetOrtho2D(w, h);

    // Render header
    if (header) {
      header->Render();
    }

    // Check if there are any routes
    bool hasRoutes = false;
    for (auto &e : registry.GetEntities()) {
      if (e->GetComponent<CRoute>()) {
        hasRoutes = true;
        break;
      }
    }

    if (!hasRoutes) {
      Renderer::DrawString(10, 110, "No routes created yet.");
      Renderer::DrawString(10, 130, "Create a route to start earning money!");
    } else {
      Renderer::DrawString(10, 70, "Click on a route to remove it:");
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
    // Handle mouse wheel scrolling in route list
    if (list) {
      list->HandleMouseWheel(wheel, direction);
      glutPostRedisplay();
    }
  }
};
