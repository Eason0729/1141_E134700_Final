#pragma once
#include <algorithm>
#include <memory>
#include <type_traits>
#include <vector>

// Forward declarations
class Entity;

// Base Component Class
class Component {
public:
  virtual ~Component() = default;
};

// Entity Class
class Entity {
public:
  Entity(int id) : id(id) {}

  template <typename T, typename... Args>
  auto AddComponent(Args &&...args) -> std::shared_ptr<T> {
    // T must be derived from Component
    static_assert(std::is_base_of_v<Component, T>, "T must be a Component");

    auto component = std::make_shared<T>(std::forward<Args>(args)...);
    components.push_back(component);
    return component;
  }

  template <typename T> auto GetComponent() -> std::shared_ptr<T> {
    for (auto &comp : components) {
      if (auto casted = std::dynamic_pointer_cast<T>(comp)) {
        return casted;
      }
    }
    return nullptr;
  }

  [[nodiscard]] auto GetID() const -> int { return id; }

private:
  int id;
  std::vector<std::shared_ptr<Component>> components;
};

// Registry Class (Simple Entity Manager)
class Registry {
public:
  auto CreateEntity() -> std::shared_ptr<Entity> {
    int id = nextId++;
    auto entity = std::make_shared<Entity>(id);
    entities.push_back(entity);
    return entity;
  }

  void DestroyEntity(int id) {
    entities.erase(
        std::ranges::remove_if(
            entities,
            [id](const std::shared_ptr<Entity> &e) { return e->GetID() == id; })
            .begin(),
        entities.end());
  }

  [[nodiscard]] auto GetEntities() const
      -> const std::vector<std::shared_ptr<Entity>> & {
    return entities;
  }

  void Clear() {
    entities.clear();
    nextId = 0;
  }

private:
  std::vector<std::shared_ptr<Entity>> entities;
  int nextId = 0;
};
