#pragma once
#include "../core/ECS.hpp"
#include "../core/Input.hpp"
#include "../core/Renderer.hpp"
#include "../core/StateMachine.hpp"
#include "DataLoader.hpp"
#include "UIElements.hpp"

class ManageAircraftStage : public UIStage {
public:
  Registry &registry;
  std::shared_ptr<StateMachine> stateMachine;
  std::shared_ptr<Entity> economyEntity;
  std::vector<UIButton> buttons;

  bool buyingMode = false;

  // New UI components
  UITabHeader *header = nullptr;
  UIList *list = nullptr;

  ManageAircraftStage(Registry &reg, const std::shared_ptr<StateMachine> &sm,
                      const std::shared_ptr<Entity> &econ)
      : registry(reg), stateMachine(sm), economyEntity(econ) {
    SetupMainView();
  }

  ~ManageAircraftStage() override {
    if (header)
      delete header;
    if (list)
      delete list;
  }

  void SetupMainView() {
    buyingMode = false;
    buttons.clear();

    // Clean up old UI components
    if (header)
      delete header;
    if (list)
      delete list;

    // Create header
    header = new UITabHeader(0, 0, 800, 50, "My Fleet");

    // Back button - positioned below header
    buttons.emplace_back(10, 60, 100, 30, "Back",
                         [this]() { stateMachine->PopState(); });

    // Buy button
    buttons.emplace_back(120, 60, 200, 30, "Buy New Aircraft", [this]() {
      buyingMode = true;
      SetupBuyView();
    });

    list = nullptr; // No list in main view, we render manually
  }

  void SetupBuyView() {
    buyingMode = true;
    buttons.clear();

    // Clean up old UI components
    if (header)
      delete header;
    if (list)
      delete list;

    // Create header
    header = new UITabHeader(0, 0, 800, 50, "Buy Aircraft");

    // Back button - positioned below header
    buttons.emplace_back(10, 60, 100, 30, "Back", [this]() {
      buyingMode = false;
      SetupMainView();
    });

    // Create scrollable list for aircraft catalog
    // List starts below back button, leaves space at bottom for cash display
    list = new UIList(10, 100, 660, 520, 35, 60);

    for (const auto &ac : DataLoader::aircraftCatalog) {
      std::string label = ac.type + " ($" +
                          std::to_string((int)(ac.price / 1000)) + "k) - " +
                          std::to_string(ac.seats) + " seats, " +
                          std::to_string((int)ac.range) + " km";

      list->AddItem(label, [this, ac]() {
        // Buy logic - check if we have enough cash
        auto economy = economyEntity->GetComponent<CEconomy>();
        if (economy && economy->cash >= ac.price) {
          economy->cash -= ac.price;
          auto ent = registry.CreateEntity();
          ent->AddComponent<CAircraft>(ac);
          std::cout << "Bought " << ac.type << " for $" << (ac.price / 1000)
                    << "k\n";
          // Go back
          buyingMode = false;
          SetupMainView();
        } else {
          std::cout << "Not enough cash to buy " << ac.type << '\n';
        }
      });
    }
  }

  void Render() override {
    int w = glutGet(GLUT_WINDOW_WIDTH);
    int h = glutGet(GLUT_WINDOW_HEIGHT);

    Renderer::SetOrtho2D(w, h);

    // Render header
    if (header) {
      header->Render();
    }

    // Display cash at bottom-left (always visible)
    auto economy = economyEntity->GetComponent<CEconomy>();
    if (economy) {
      float scale = InputManager::Get().GetScale();
      float logicalHeight = h / scale;

      std::string cashText =
          "Cash: $" + std::to_string((int)(economy->cash / 1000)) + "k";

      // Draw background box for cash
      glColor3f(0.1f, 0.1f, 0.1f);
      Renderer::DrawBox(10, logicalHeight - 40, 200, 30);

      Renderer::DrawString(15, logicalHeight - 20, cashText);
    }

    // Render content based on mode
    if (!buyingMode) {
      // My Fleet view - show aircraft list manually
      int y = 110;
      auto entities = registry.GetEntities();
      bool hasAircraft = false;

      for (auto &e : entities) {
        if (auto ac = e->GetComponent<CAircraft>()) {
          hasAircraft = true;
          std::string info = ac->data.type +
                             (ac->is_assigned ? " [ROUTED]" : " [IDLE]") +
                             " - " + std::to_string(ac->data.seats) + " seats";
          Renderer::DrawString(10, (float)y, info);
          y += 25;
        }
      }

      if (!hasAircraft) {
        Renderer::DrawString(10, 110,
                             "No aircraft yet. Buy some to start flying!");
      }
    } else {
      // Buy mode - render the scrollable list
      if (list) {
        list->Render();
      }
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

      // Check list first if in buy mode
      if (buyingMode && list) {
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
    // Handle mouse wheel scrolling in buy mode
    if (buyingMode && list) {
      list->HandleMouseWheel(wheel, direction);
      glutPostRedisplay();
    }
  }
};
