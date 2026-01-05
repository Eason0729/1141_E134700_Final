#include <GL/glew.h>
#include <GL/freeglut.h>
#include "core/ECS.hpp"
#include "core/Input.hpp"
#include "core/StateMachine.hpp"
#include "game/DataLoader.hpp"
#include "game/GlobeStage.hpp"
#include <iostream>

// Global Systems
Registry registry;
std::shared_ptr<StateMachine> stateMachine;

void Display() {
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  stateMachine->Render();
  glutSwapBuffers();
}

void Idle() {
  stateMachine->Update(0.016f); // Fixed dt for now
  glutPostRedisplay();
}

void Mouse(int button, int state, int x, int y) {
  stateMachine->OnMouseClick(button, state, x, y);
}

void Keyboard(unsigned char key, int x, int y) {
  stateMachine->OnKeyboard(key, x, y);
}

void MouseWheel(int wheel, int direction, int x, int y) {
  stateMachine->OnMouseWheel(wheel, direction, x, y);
}

auto main(int argc, char **argv) -> int {
  // 1. Init GLUT
  glutInit(&argc, argv);
  glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
  glutInitWindowSize(1280, 720);
  glutCreateWindow("Airline3000");

  // 2. Init GLEW
  GLenum err = glewInit();
  if (GLEW_OK != err) {
    std::cerr << "GLEW Error: " << glewGetErrorString(err) << '\n';
    return 1;
  }

  // 3. Init Game Systems
  InputManager::Get().Init();
  stateMachine = std::make_shared<StateMachine>();

  // 4. Load Data
  // Note: Paths are relative to CWD. If running from build/, we need to go up?
  // Let's assume user runs from project root for now.
  DataLoader::LoadCities("assets/airports.csv", registry);
  DataLoader::LoadAircrafts("assets/aircrafts.csv");

  // 5. Start Game
  auto globe = std::make_shared<GlobeStage>(registry, stateMachine);
  stateMachine->PushState(globe);

  // 6. Set Callbacks
  glutDisplayFunc(Display);
  glutIdleFunc(Idle);
  glutMouseFunc(Mouse);
  glutMouseWheelFunc(MouseWheel);
  glutKeyboardFunc(Keyboard);

  // 7. Loop
  std::cout << "Starting Airline3000...\n";
  // Set clear color
  glClearColor(0.0f, 0.0f, 0.1f, 1.0f);

  glutMainLoop();

  return 0;
}
