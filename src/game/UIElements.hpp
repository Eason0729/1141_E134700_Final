#pragma once
#include "../core/Input.hpp"
#include "../core/Renderer.hpp"
#include <algorithm>
#include <functional>
#include <string>
#include <vector>

class UIBox {
public:
  float x, y, w, h;
  std::string title;

  UIBox(float x, float y, float w, float h, std::string t = "")
      : x(x), y(y), w(w), h(h), title(std::move(t)) {}

  void Render() {
    glColor3f(1.0f, 1.0f, 1.0f);
    Renderer::DrawBox(x, y, w, h);
    if (!title.empty()) {
      Renderer::DrawString(x + 5, y + 20, title);
    }
  }

  auto Contains(float mx, float my) -> bool {
    return mx >= x && mx <= x + w && my >= y && my <= y + h;
  }
};

class UIButton {
public:
  float x, y, w, h;
  std::string label;
  std::function<void()> onClick;
  bool enabled = true;

  UIButton(float x, float y, float w, float h, std::string l,
           std::function<void()> cb)
      : x(x), y(y), w(w), h(h), label(std::move(l)), onClick(std::move(cb)) {}

  void Render() {
    if (enabled) {
      glColor3f(0.8f, 0.8f, 0.8f);
    } else {
      glColor3f(0.4f, 0.4f, 0.4f);
    }
    Renderer::DrawBox(x, y, w, h);

    // Center text roughly
    float textScale = 0.15f;
    // Approx width of char is 60 units/scale?
    // Let's just align left + padding for now
    Renderer::DrawString(x + 10, y + h / 2 + 5, label, textScale);
  }

  auto HandleClick(float mx, float my) -> bool {
    if (enabled && mx >= x && mx <= x + w && my >= y && my <= y + h) {
      if (onClick)
        onClick();
      return true;
    }
    return false;
  }
};

// UI Tab Header - displays a title bar at the top
class UITabHeader {
public:
  float x, y, w, h;
  std::string title;
  float textScale;

  UITabHeader(float x, float y, float w, float h, std::string t,
              float scale = 0.2f)
      : x(x), y(y), w(w), h(h), title(std::move(t)), textScale(scale) {}

  void Render() {
    // Draw background box for header
    glColor3f(0.2f, 0.3f, 0.5f);
    Renderer::DrawBox(x, y, w, h);

    // Draw title text centered in the header
    Renderer::DrawString(x + 10, y + h / 2 + 5, title, textScale);
  }
};

// UI List - handles scrollable list of items with automatic layout
class UIList {
public:
  float x, y, w, h; // List container bounds
  float itemHeight;
  int scrollOffset = 0;
  std::vector<UIButton> items;
  std::vector<UIButton> controlButtons;
  float bottomMargin; // Space to leave at bottom for other UI elements

  UIList(float x, float y, float w, float h, float itemH = 35.0f,
         float bottomMargin = 50.0f)
      : x(x), y(y), w(w), h(h), itemHeight(itemH), bottomMargin(bottomMargin) {}

  // Calculate maximum visible items based on container height
  [[nodiscard]] auto GetMaxVisibleItems() const -> int {
    return static_cast<int>((h - bottomMargin) / itemHeight);
  }

  // Add an item to the list
  void AddItem(const std::string &label,
               const std::function<void()> &callback) {
    // Items will be positioned during Render() based on scroll offset
    items.emplace_back(0, 0, w - 10, itemHeight - 5, label, callback);
  }

  // Clear all items
  void Clear() {
    items.clear();
    controlButtons.clear();
    scrollOffset = 0;
  }

  // Check if scrolling is needed
  [[nodiscard]] auto NeedsScrolling() const -> bool {
    return items.size() > static_cast<size_t>(GetMaxVisibleItems());
  }

  // Scroll up
  void ScrollUp() {
    if (scrollOffset > 0) {
      scrollOffset--;
    }
  }

  // Scroll down
  void ScrollDown() {
    int maxVisible = GetMaxVisibleItems();
    if (scrollOffset + maxVisible < static_cast<int>(items.size())) {
      scrollOffset++;
    }
  }

  // Update item positions and setup control buttons
  void UpdateLayout() {
    controlButtons.clear();

    int maxVisible = GetMaxVisibleItems();

    // Add scroll up button if we can scroll up
    if (NeedsScrolling() && scrollOffset > 0) {
      controlButtons.emplace_back(x + w - 90, y, 80, 30, "Up",
                                  [this]() { ScrollUp(); });
    }

    // Position visible items
    float currentY = y;
    for (size_t i = scrollOffset;
         i < items.size() && static_cast<int>(i) < scrollOffset + maxVisible;
         ++i) {
      items[i].x = x;
      items[i].y = currentY;
      items[i].w = w - 10;
      items[i].h = itemHeight - 5;
      currentY += itemHeight;
    }
  }

  // Render the list
  void Render() {
    UpdateLayout();

    int maxVisible = GetMaxVisibleItems();

    // Render visible items
    for (size_t i = scrollOffset;
         i < items.size() && static_cast<int>(i) < scrollOffset + maxVisible;
         ++i) {
      items[i].Render();
    }

    // Render scroll indicator if needed
    if (NeedsScrolling()) {
      std::string scrollInfo =
          "Item " + std::to_string(scrollOffset + 1) + "-" +
          std::to_string(std::min(scrollOffset + maxVisible,
                                  static_cast<int>(items.size()))) +
          " of " + std::to_string(items.size());
      Renderer::DrawString(x + w - 200, y - 10, scrollInfo, 0.12f);
    }

    // Render control buttons
    for (auto &btn : controlButtons) {
      btn.Render();
    }
  }

  // Handle click events
  auto HandleClick(float mx, float my) -> bool {
    // Check control buttons first
    for (auto &btn : controlButtons) {
      if (btn.HandleClick(mx, my)) {
        return true;
      }
    }

    // Check visible items
    int maxVisible = GetMaxVisibleItems();
    for (size_t i = scrollOffset;
         i < items.size() && static_cast<int>(i) < scrollOffset + maxVisible;
         ++i) {
      if (items[i].HandleClick(mx, my)) {
        return true;
      }
    }

    return false;
  }

  // Mouse wheel support
  void HandleMouseWheel(int wheel, int direction) {
    if (direction > 0) {
      ScrollUp();
    } else if (direction < 0) {
      ScrollDown();
    }
  }
};
