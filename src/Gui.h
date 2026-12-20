#pragma once

#include <SFML/Graphics.hpp>

#include "../modules/Models.h"
#include "Scheduler.h"

// Gui.h - all SFML drawing and button hit-testing (spec sections 7 and 16).
// Only Gui.cpp and main.cpp include this header; modules and Scheduler stay
// SFML-free so the tests build without SFML.

// Mutable state the main loop owns alongside the Scheduler.
struct AppState {
  bool running;
  int speedIdx;      // 0 = 1x, 1 = 2x, 2 = 5x
  int datasetIdx;    // index into the hard-coded data set list
  bool agingOn;      // mirror of Scheduler::setAging
  float secondsPerTick;
  int randomJobSeq;  // next id handed to Add Random Job
};

// Ids of the top-bar buttons (spec section 16).
enum ButtonId {
  BTN_NONE = -1,
  BTN_START,
  BTN_STEP,
  BTN_SPEED,
  BTN_POLICY,
  BTN_AGING,
  BTN_DATASET,
  BTN_ADDJOB,
  BTN_SAVE
};

class Gui {
public:
  // Loads the bundled font; false (and a stderr message) when missing. O(font).
  bool loadFont(const char* path);
  // Button id at (x, y) or BTN_NONE; the Aging button is hidden under FCFS. O(1).
  int hitTest(int x, int y, const Scheduler& s) const;
  // Draws every panel from live Scheduler values, nothing hard-coded. O(N + log).
  void drawAll(sf::RenderWindow& window, const Scheduler& s, const AppState& st);

private:
  sf::Font font;

  // Draws one text run. O(length).
  void drawText(sf::RenderWindow& w, const char* str, float x, float y, unsigned size,
                sf::Color c);
  // Draws a filled rectangle. O(1).
  void fillRect(sf::RenderWindow& w, float x, float y, float bw, float bh, sf::Color c);
  // Top bar: buttons, tick counter and the status line. O(1).
  void drawTopBar(sf::RenderWindow& w, const Scheduler& s, const AppState& st);
  // Left panel: one card per node with GPU/memory bars. O(N * running).
  void drawNodes(sf::RenderWindow& w, const Scheduler& s, const AppState& st);
  // Middle panel: pending, waiting and running lists. O(n).
  void drawQueues(sf::RenderWindow& w, const Scheduler& s, const AppState& st);
  // Right panel: metric values and the DONE banner. O(J).
  void drawMetrics(sf::RenderWindow& w, const Scheduler& s, const AppState& st);
  // Bottom panel: per-node Gantt rows for finished and running jobs. O(J).
  void drawGantt(sf::RenderWindow& w, const Scheduler& s, const AppState& st);
};
