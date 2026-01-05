#pragma once
#include "../core/ECS.hpp"
#include "../core/Input.hpp"
#include "../core/Renderer.hpp"
#include "../core/StateMachine.hpp"
#include "Components.hpp"
#include "ManageAircraftStage.hpp"
#include "ManageRoutesStage.hpp"
#include "RouteWizardStage.hpp"
#include "UIElements.hpp"
#include <GL/freeglut.h>
#include <cmath>

class GlobeStage : public UIStage {
public:
  Registry &registry;
  std::shared_ptr<StateMachine> stateMachine;

  float globeRotation = 0.0f; // Rotation around north pole (Y-axis)
  float camDist = 3.0f;
  bool autoRotate = false; // Disabled by default, user controls rotation

  // Economy
  std::shared_ptr<Entity> economyEntity;

  // UI
  std::vector<UIButton> buttons;
  int currentTurn = 1;

  // Earth texture
  GLuint earthTextureID = 0;

  GlobeStage(Registry &reg, std::shared_ptr<StateMachine> sm)
      : registry(reg), stateMachine(std::move(sm)) {

    // Create or find economy entity
    economyEntity = nullptr;
    for (auto &e : registry.GetEntities()) {
      if (e->GetComponent<CEconomy>()) {
        economyEntity = e;
        break;
      }
    }
    if (!economyEntity) {
      economyEntity = registry.CreateEntity();
      economyEntity->AddComponent<CEconomy>(1000000.0); // Start with $1M
    }

    SetupButtons();
    LoadEarthTexture();
  }

  void LoadEarthTexture() {
    earthTextureID =
        InputManager::LoadJPEGTexture("assets/Earthmap1000x500.jpg");
    if (earthTextureID == 0) {
      std::cerr << "Warning: Failed to load earth texture\n";
    }
  }

  void SetupButtons() {
    buttons.clear();

    // Top row buttons with better spacing
    buttons.emplace_back(10, 10, 120, 35, "Fleet", [this]() {
      stateMachine->PushState(std::make_shared<ManageAircraftStage>(
          registry, stateMachine, economyEntity));
    });

    buttons.emplace_back(140, 10, 120, 35, "New Route", [this]() {
      stateMachine->PushState(
          std::make_shared<RouteWizardStage>(registry, stateMachine));
    });

    buttons.emplace_back(270, 10, 120, 35, "Routes", [this]() {
      stateMachine->PushState(
          std::make_shared<ManageRoutesStage>(registry, stateMachine));
    });

    buttons.emplace_back(400, 10, 120, 35, "Next Turn",
                         [this]() { ProcessTurn(); });
  }

  void ProcessTurn() {
    currentTurn++;
    auto economy = economyEntity->GetComponent<CEconomy>();
    if (!economy)
      return;

    // Calculate income from routes
    double turnIncome = 0.0;
    for (auto &e : registry.GetEntities()) {
      auto route = e->GetComponent<CRoute>();
      if (route && !route->assignedAircraftIds.empty()) {
        // Simple income calculation: $50k per route per turn
        // In a real game, this would depend on aircraft quality, distance, etc.
        turnIncome += 50000.0 * route->assignedAircraftIds.size();
      }
    }

    economy->cash += turnIncome;
    std::cout << "Turn " << currentTurn << " - Income: $"
              << (turnIncome / 1000.0) << "k\n";
  }

  void Update(float dt) override {
    // Auto-rotate globe slowly if enabled
    if (autoRotate) {
      globeRotation += dt * 10.0f;
    }
  }

  void Render() override {
    int w = glutGet(GLUT_WINDOW_WIDTH);
    int h = glutGet(GLUT_WINDOW_HEIGHT);

    // 1. Render 3D World
    Renderer::SetPerspective(w, h);

    // View from the side of the globe (equator level)
    // Camera looks at origin from distance along Z-axis
    gluLookAt(0, 0, camDist, // Eye position (looking from front)
              0, 0, 0,       // Look at origin
              0, 1, 0);      // Up is Y-axis (north pole)

    glPushMatrix();

    // Rotate around Y-axis (north pole is up)
    glRotatef(globeRotation, 0, 1, 0);

    // Draw Earth with texture if available
    if (earthTextureID != 0) {
      RenderTexturedSphere();
    } else {
      // Fallback to wireframe
      glColor3f(0.1f, 0.2f, 0.4f);
      glutWireSphere(1.0, 32, 32);
    }

    // Draw Cities (2x larger)
    RenderCities();

    // Draw Flight Routes
    RenderFlightRoutes();

    glPopMatrix();

    // 2. Render UI
    Renderer::SetOrtho2D(w, h);

    // Info Box - Display actual cash at bottom-left
    auto economy = economyEntity->GetComponent<CEconomy>();
    if (economy) {
      float scale = InputManager::Get().GetScale();
      float logicalHeight = glutGet(GLUT_WINDOW_HEIGHT) / scale;

      std::string cashText =
          "Cash: $" + std::to_string((int)(economy->cash / 1000.0)) + "k";
      std::string turnText = "Turn: " + std::to_string(currentTurn);

      // Draw from bottom up
      Renderer::DrawString(10, logicalHeight - 20, cashText);
      Renderer::DrawString(10, logicalHeight - 40, turnText);
    }

    for (auto &btn : buttons) {
      btn.Render();
    }
  }

  void RenderCities() {
    glPointSize(10.0f);
    glBegin(GL_POINTS);
    for (const auto &entity : registry.GetEntities()) {
      auto city = entity->GetComponent<CCity>();
      if (city) {
        // Check if city has any routes (connected)
        bool hasRoutes = false;
        for (const auto &routeEntity : registry.GetEntities()) {
          auto route = routeEntity->GetComponent<CRoute>();
          if (route && (route->originCityId == entity->GetID() ||
                        route->destCityId == entity->GetID())) {
            hasRoutes = true;
            break;
          }
        }

        // Green if connected, white if not
        if (hasRoutes) {
          glColor3f(0.2f, 1.0f, 0.2f);
        } else {
          glColor3f(1.0f, 1.0f, 1.0f);
        }

        glVertex3f(city->x, city->y, city->z);
      }
    }
    glEnd();
  }

  void RenderFlightRoutes() {
    glLineWidth(2.0f);

    for (const auto &routeEntity : registry.GetEntities()) {
      auto route = routeEntity->GetComponent<CRoute>();
      if (!route)
        continue;

      // Find origin and destination cities
      std::shared_ptr<CCity> originCity = nullptr;
      std::shared_ptr<CCity> destCity = nullptr;

      for (const auto &entity : registry.GetEntities()) {
        if (entity->GetID() == route->originCityId) {
          originCity = entity->GetComponent<CCity>();
        }
        if (entity->GetID() == route->destCityId) {
          destCity = entity->GetComponent<CCity>();
        }
        if (originCity && destCity)
          break;
      }

      if (!originCity || !destCity)
        continue;

      // Draw route line
      // Color based on whether route has assigned aircraft
      if (!route->assignedAircraftIds.empty()) {
        glColor4f(1.0f, 0.8f, 0.0f, 0.8f); // Gold for active routes
      } else {
        glColor4f(0.5f, 0.5f, 0.8f, 0.6f); // Light blue for inactive routes
      }

      // Draw curved arc between cities (great circle approximation)
      DrawGreatCircleArc(originCity->x, originCity->y, originCity->z,
                         destCity->x, destCity->y, destCity->z);
    }

    glLineWidth(1.0f);
  }

  void DrawGreatCircleArc(float x1, float y1, float z1, float x2, float y2,
                          float z2) {
    const int segments = 20;
    glBegin(GL_LINE_STRIP);

    for (int i = 0; i <= segments; ++i) {
      float t = (float)i / segments;

      // Spherical linear interpolation (SLERP)
      // Calculate angle between points
      float dot = x1 * x2 + y1 * y2 + z1 * z2;
      float angle = std::acos(std::clamp(dot, -1.0f, 1.0f));

      if (angle < 0.001f) {
        // Points are too close, just draw straight line
        float x = x1 + t * (x2 - x1);
        float y = y1 + t * (y2 - y1);
        float z = z1 + t * (z2 - z1);
        glVertex3f(x, y, z);
      } else {
        // SLERP formula
        float sinAngle = std::sin(angle);
        float a = std::sin((1.0f - t) * angle) / sinAngle;
        float b = std::sin(t * angle) / sinAngle;

        float x = a * x1 + b * x2;
        float y = a * y1 + b * y2;
        float z = a * z1 + b * z2;

        // Normalize to keep on sphere surface (radius 1.0)
        float len = std::sqrt(x * x + y * y + z * z);
        if (len > 0.0f) {
          x /= len;
          y /= len;
          z /= len;
        }

        // Lift slightly above surface for visibility
        glVertex3f(x * 1.01f, y * 1.01f, z * 1.01f);
      }
    }

    glEnd();
  }

  void RenderTexturedSphere() {
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, earthTextureID);
    glColor3f(1.0f, 1.0f, 1.0f); // White to show texture colors

    const float radius = 1.0f;
    const int slices = 64;
    const int stacks = 64;

    for (int i = 0; i < stacks; ++i) {
      float lat0 = M_PI * (-0.5f + (float)i / stacks);
      float lat1 = M_PI * (-0.5f + (float)(i + 1) / stacks);
      float z0 = std::sin(lat0);
      float z1 = std::sin(lat1);
      float r0 = std::cos(lat0);
      float r1 = std::cos(lat1);

      glBegin(GL_QUAD_STRIP);
      for (int j = 0; j <= slices; ++j) {
        float lng = 2.0f * M_PI * (float)j / slices - M_PI;
        float cosL = std::cos(lng);
        float sinL = std::sin(lng);

        // Texture coordinates
        float s = (float)j / slices;
        float t0 = (float)i / stacks;
        float t1 = (float)(i + 1) / stacks;

        glTexCoord2f(s, 1.0f - t0);
        glNormal3f(sinL * r0, z0, cosL * r0);
        glVertex3f(radius * sinL * r0, radius * z0, radius * cosL * r0);

        glTexCoord2f(s, 1.0f - t1);
        glNormal3f(sinL * r1, z1, cosL * r1);
        glVertex3f(radius * sinL * r1, radius * z1, radius * cosL * r1);
      }
      glEnd();
    }

    glDisable(GL_TEXTURE_2D);
  }

  void OnMouseClick(int button, int state, int x, int y) override {
    if (state == GLUT_DOWN) {
      float sx, sy;
      InputManager::Get().GetScaledMouse(x, y, sx, sy);

      // UI Clicks
      for (auto &btn : buttons) {
        if (btn.HandleClick(sx, sy))
          return;
      }

      // 3D Picking logic would go here.
    }
  }

  void OnMouseWheel(int wheel, int direction, int x, int y) override {
    // Scroll to rotate the globe
    // direction: 1 = scroll up, -1 = scroll down
    globeRotation += direction * 5.0f;

    // Disable auto-rotation when user scrolls
    autoRotate = false;
  }

  void OnKeyboard(unsigned char key, int x, int y) override {
    if (key == 'a') {
      globeRotation -= 5.0f;
      autoRotate = false;
    }
    if (key == 'd') {
      globeRotation += 5.0f;
      autoRotate = false;
    }
    if (key == 'q')
      camDist -= 0.1f;
    if (key == 'e')
      camDist += 0.1f;
    if (key == 'r')
      autoRotate = !autoRotate; // Toggle auto-rotation

    // Clamp camera distance
    if (camDist < 1.5f)
      camDist = 1.5f;
    if (camDist > 10.0f)
      camDist = 10.0f;
  }
};
