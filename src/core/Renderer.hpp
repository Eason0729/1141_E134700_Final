#pragma once
#include "Input.hpp"
#include <GL/freeglut.h>
#include <GL/glew.h>
#include <iostream>
#include <string>

class Renderer {
public:
  static void SetOrtho2D(int width, int height) {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    // Apply UI scale factor for proper scaling
    float scale = InputManager::Get().GetScale();
    gluOrtho2D(0, width / scale, height / scale,
               0); // Top-left origin with scaling
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
  }

  static void SetPerspective(int width, int height) {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0f, (float)width / (float)height, 0.1f, 100.0f);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glEnable(GL_DEPTH_TEST);
  }

  // Draws text using glutStrokeString.
  // x, y: Position
  // scale: Scale of the text (0.1f - 0.2f is usually good for stroke fonts in
  // window coords)
  static void DrawString(float x, float y, const std::string &text,
                         float scale = 0.15f) {
    glPushMatrix();
    glTranslatef(x, y, 0);
    glScalef(scale, -scale, scale); // Flip Y because Ortho top-left is 0,0
                                    // usually but stroke font builds up

    // Actually GLUT stroke fonts are built upright.
    // If our Ortho has 0 at top and Height at bottom:
    // Text rendering usually requires some adjustment.
    // Let's assume standard handling:
    // glutStrokeString renders starting at 0,0 locally.

    for (char c : text) {
      glutStrokeCharacter(GLUT_STROKE_ROMAN, c);
    }

    glPopMatrix();
  }

  // Draw a wireframe box
  static void DrawBox(float x, float y, float w, float h) {
    glBegin(GL_LINE_LOOP);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();
  }

  // Draw a filled rect
  static void DrawRect(float x, float y, float w, float h) {
    glBegin(GL_QUADS);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();
  }
};
