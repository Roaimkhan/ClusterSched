// main.cpp - window loop; owns the Scheduler and wires the GUI buttons to it
// (spec sections 16 and 17). Only this file and Gui.cpp include SFML.

#include <SFML/Graphics.hpp>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>

#include "Gui.h"
#include "Scheduler.h"

// Hard-coded data set list so no file dialog is needed (spec section 16).
struct Dataset {
  const char* label;
  const char* path;
};
static const Dataset kDatasets[] = {
    {"small", "data/jobs_small.txt"},
    {"deps", "data/jobs_deps.txt"},
    {"cycle", "data/jobs_cycle.txt"},
    {"large", "data/jobs_large.txt"},
};
static const int kDatasetCount = 4;
static const float kSpeeds[3] = {1.0f, 0.5f, 0.2f};

// Builds a random job for Add Random Job (8-GPU jobs are rare). O(1).
static Job randomJob(int id) {
  Job j;
  memset(&j, 0, sizeof(Job));
  j.id = id;
  snprintf(j.name, sizeof(j.name), "job-%d", id);
  static const int gpuChoices[5] = {0, 1, 2, 4, 8};
  int r = rand() % 100;
  int pick = r < 15 ? 0 : (r < 45 ? 1 : (r < 75 ? 2 : (r < 95 ? 3 : 4)));
  j.gpus = gpuChoices[pick];
  j.memGB = 8 + rand() % 193;
  j.duration = 2 + rand() % 11;
  j.priority = 1 + rand() % 5;
  j.submitTick = 0;
  j.readyTick = -1;
  j.startTick = -1;
  j.endTick = -1;
  j.nodeId = -1;
  j.indegree = 0;
  j.kahnIn = 0;
  j.effPriority = j.priority;
  j.status = NOT_SUBMITTED;
  j.reason[0] = '\0';
  return j;
}

// Loads a data set into a fresh scheduler state; keeps warnings in lastMessage. O(J log J).
static void loadDataset(Scheduler& sched, int idx) {
  sched.reset();
  sched.loadNodes("data/nodes.txt");
  bool ok = sched.loadJobs(kDatasets[idx].path);
  if (ok && sched.lastMessage[0] == '\0') {
    snprintf(sched.lastMessage, sizeof(sched.lastMessage), "loaded %s", kDatasets[idx].path);
  }
}

// Applies the action for a clicked top-bar button. O(1) per button.
static void handleButton(int btn, Scheduler& sched, AppState& st) {
  if (btn == BTN_NONE) return;
  if (btn == BTN_START) {
    if (!sched.isFinished()) st.running = !st.running;
  } else if (btn == BTN_STEP) {
    sched.step();
  } else if (btn == BTN_SPEED) {
    st.speedIdx = (st.speedIdx + 1) % 3;
    st.secondsPerTick = kSpeeds[st.speedIdx];
  } else if (btn == BTN_POLICY) {
    sched.setPolicy(sched.getPolicy() == POLICY_PRIORITY ? POLICY_FCFS : POLICY_PRIORITY);
  } else if (btn == BTN_AGING) {
    st.agingOn = !st.agingOn;
    sched.setAging(st.agingOn);
  } else if (btn == BTN_DATASET) {
    st.running = false;
    st.datasetIdx = (st.datasetIdx + 1) % kDatasetCount;
    loadDataset(sched, st.datasetIdx);
  } else if (btn == BTN_ADDJOB) {
    st.running = false;
    Job j = randomJob(st.randomJobSeq++);
    sched.addJob(j);
    if (sched.lastMessage[0] == '\0') {
      snprintf(sched.lastMessage, sizeof(sched.lastMessage), "added %s at tick %d", j.name,
               sched.tick());
    }
  } else if (btn == BTN_SAVE) {
    bool saved = sched.saveReport("report.txt", "report.csv");
    snprintf(sched.lastMessage, sizeof(sched.lastMessage),
             saved ? "saved report.txt and report.csv" : "save report failed");
  }
}

int main() {
  srand((unsigned)time(nullptr));

  Scheduler sched;
  Gui gui;
  if (!gui.loadFont("data/font.ttf")) return 1;

  AppState st;
  st.running = false;
  st.speedIdx = 0;
  st.datasetIdx = 0;
  st.agingOn = false;
  st.secondsPerTick = kSpeeds[0];
  st.randomJobSeq = 1000;

  sched.loadNodes("data/nodes.txt");
  bool ok = sched.loadJobs(kDatasets[0].path);
  if (ok && sched.lastMessage[0] == '\0') {
    snprintf(sched.lastMessage, sizeof(sched.lastMessage), "loaded %s", kDatasets[0].path);
  }

#if SFML_VERSION_MAJOR >= 3
  // SFML 3: VideoMode takes a Vector2u.
  sf::RenderWindow window(sf::VideoMode(sf::Vector2u(1280, 720)),
                          "ClusterSched - AI Computing Resource Allocation");
#else
  sf::RenderWindow window(sf::VideoMode(1280, 720),
                          "ClusterSched - AI Computing Resource Allocation");
#endif
  window.setFramerateLimit(60);
  sf::Clock clock;
  float acc = 0.0f;

  while (window.isOpen()) {
#if SFML_VERSION_MAJOR >= 3
    // SFML 3: pollEvent returns an optional Event; dispatch with is/getIf.
    while (auto ev = window.pollEvent()) {
      if (ev->is<sf::Event::Closed>()) window.close();
      if (const auto* mb = ev->getIf<sf::Event::MouseButtonPressed>()) {
        if (mb->button == sf::Mouse::Button::Left) {
          handleButton(gui.hitTest(mb->position.x, mb->position.y, sched), sched, st);
        }
      }
    }
#else
    // SFML 2 (spec section 0): classic event struct.
    sf::Event event;
    while (window.pollEvent(event)) {
      if (event.type == sf::Event::Closed) window.close();
      if (event.type == sf::Event::MouseButtonPressed &&
          event.mouseButton.button == sf::Mouse::Left) {
        handleButton(gui.hitTest(event.mouseButton.x, event.mouseButton.y, sched), sched, st);
      }
    }
#endif

    float dt = clock.restart().asSeconds();
    if (st.running && !sched.isFinished()) {
      acc += dt;
      while (acc >= st.secondsPerTick) {
        sched.step();
        acc -= st.secondsPerTick;
      }
    }
    if (sched.isFinished()) st.running = false;  // auto-pause at the end

    window.clear(sf::Color(28, 30, 38));
    gui.drawAll(window, sched, st);
    window.display();
  }
  return 0;
}
