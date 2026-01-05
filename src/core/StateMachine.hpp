#pragma once
#include <memory>
#include <vector>

// Abstract Base Class for a Game/UI Stage
class UIStage {
public:
  virtual ~UIStage() = default;

  virtual void OnEnter() {}
  virtual void OnExit() {}
  virtual void Update(float dt) {}
  virtual void Render() {}

  // Input events can be added here
  virtual void OnMouseClick(int button, int state, int x, int y) {}
  virtual void OnMouseMove(int x, int y) {}
  virtual void OnMouseWheel(int wheel, int direction, int x, int y) {}
  virtual void OnKeyboard(unsigned char key, int x, int y) {}
};

// State Machine Processor
class StateMachine {
public:
  void ChangeState(const std::shared_ptr<UIStage> &newState) {
    if (!stages.empty()) {
      stages.back()->OnExit();
      stages.pop_back();
    }
    stages.push_back(newState);
    stages.back()->OnEnter();
  }

  void PushState(const std::shared_ptr<UIStage> &newState) {
    if (!stages.empty()) {
      // Optional: Pause current state?
    }
    stages.push_back(newState);
    stages.back()->OnEnter();
  }

  void PopState() {
    if (!stages.empty()) {
      stages.back()->OnExit();
      stages.pop_back();
    }
    if (!stages.empty()) {
      // Optional: Resume previous state?
    }
  }

  void Update(float dt) {
    if (!stages.empty()) {
      stages.back()->Update(dt);
    }
  }

  void Render() {
    // Render all states? Or just top? Usually just top for opaque screens.
    // Let's render just top for now implementation simplicity.
    if (!stages.empty()) {
      stages.back()->Render();
    }
  }

  // Input forwarding
  void OnMouseClick(int button, int state, int x, int y) {
    if (!stages.empty())
      stages.back()->OnMouseClick(button, state, x, y);
  }

  void OnMouseMove(int x, int y) {
    if (!stages.empty())
      stages.back()->OnMouseMove(x, y);
  }

  void OnMouseWheel(int wheel, int direction, int x, int y) {
    if (!stages.empty())
      stages.back()->OnMouseWheel(wheel, direction, x, y);
  }

  void OnKeyboard(unsigned char key, int x, int y) {
    if (!stages.empty())
      stages.back()->OnKeyboard(key, x, y);
  }

private:
  std::vector<std::shared_ptr<UIStage>> stages;
};
