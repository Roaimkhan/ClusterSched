#pragma once

#include <SFML/Graphics.hpp>

#include "../modules/Models.h"
#include "Scheduler.h"

struct AppState {
  bool running;
  int speedIdx;
  int datasetIdx;
  bool agingOn;
  float secondsPerTick;
  int randomJobSeq;
};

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
  bool loadFont(const char* path);
  int hitTest(int x, int y, const Scheduler& s) const;
  void drawAll(sf::RenderWindow& window, const Scheduler& s, const AppState& st);

private:
  sf::Font font;

  void drawText(sf::RenderWindow& w, const char* str, float x, float y, unsigned size,
                sf::Color c);
  void fillRect(sf::RenderWindow& w, float x, float y, float bw, float bh, sf::Color c);
  void drawTopBar(sf::RenderWindow& w, const Scheduler& s, const AppState& st);
  void drawNodes(sf::RenderWindow& w, const Scheduler& s, const AppState& st);
  void drawQueues(sf::RenderWindow& w, const Scheduler& s, const AppState& st);
  void drawMetrics(sf::RenderWindow& w, const Scheduler& s, const AppState& st);
  void drawGantt(sf::RenderWindow& w, const Scheduler& s, const AppState& st);
};
