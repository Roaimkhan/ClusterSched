#include "Gui.h"

#include <cstdio>
#include <cstring>

// Panel rectangles from spec section 16.
static const float kNodesX = 10, kNodesY = 60, kNodesW = 410, kNodesH = 370;
static const float kQueuesX = 430, kQueuesY = 60, kQueuesW = 420, kQueuesH = 370;
static const float kMetricsX = 860, kMetricsY = 60, kMetricsW = 410, kMetricsH = 370;
static const float kGanttX = 10, kGanttY = 440, kGanttW = 1260, kGanttH = 270;

// Top-bar button rectangles (label text is composed at draw time).
struct BtnRect { float x, y, w, h; int id; };
static const BtnRect kButtons[] = {
    {10, 6, 90, 30, BTN_START},     {106, 6, 60, 30, BTN_STEP},
    {172, 6, 95, 30, BTN_SPEED},    {273, 6, 140, 30, BTN_POLICY},
    {419, 6, 100, 30, BTN_AGING},   {525, 6, 150, 30, BTN_DATASET},
    {681, 6, 140, 30, BTN_ADDJOB},  {827, 6, 110, 30, BTN_SAVE},
};
static const int kButtonCount = 8;
static const char* kSpeedLabels[3] = {"1x", "2x", "5x"};
static const char* kDatasetLabels[4] = {"small", "deps", "cycle", "large"};

// Panel background / text colors. O(1).
static sf::Color panelBg() { return sf::Color(38, 42, 52); }
static sf::Color panelFg() { return sf::Color(232, 234, 242); }
static sf::Color dimFg() { return sf::Color(196, 200, 212); }

// Bar color by fill ratio: green below 50%, yellow to 80%, red above. O(1).
static sf::Color barColor(double pct) {
  if (pct < 0.5) return sf::Color(70, 180, 90);
  if (pct <= 0.8) return sf::Color(230, 200, 60);
  return sf::Color(220, 80, 70);
}

// Deterministic per-job colour from the job id (spec section 16). O(1).
static sf::Color jobColor(int id) {
  return sf::Color((id * 47) % 200 + 55, (id * 91) % 200 + 55, (id * 133) % 200 + 55);
}

// Lighter shade used for jobs still running. O(1).
static sf::Color lighter(sf::Color c) {
  int r = c.r + 55 > 255 ? 255 : c.r + 55;
  int g = c.g + 55 > 255 ? 255 : c.g + 55;
  int b = c.b + 55 > 255 ? 255 : c.b + 55;
  // plain unsigned char converts to both SFML color types (2.x Uint8, 3.x fixed-width)
  return sf::Color((unsigned char)r, (unsigned char)g, (unsigned char)b);
}

bool Gui::loadFont(const char* path) {
#if SFML_VERSION_MAJOR >= 3
  if (!font.openFromFile(path)) {  // SFML 3 renamed loadFromFile
#else
  if (!font.loadFromFile(path)) {
#endif
    fprintf(stderr, "ClusterSched: cannot load font file %s\n", path);
    return false;
  }
  return true;
}

void Gui::drawText(sf::RenderWindow& w, const char* str, float x, float y, unsigned size,
                   sf::Color c) {
#if SFML_VERSION_MAJOR >= 3
  // SFML 3 Text has no default constructor or setFont; the font goes in the ctor.
  sf::Text t(font, str, size);
#else
  sf::Text t;
  t.setFont(font);
  t.setString(str);
  t.setCharacterSize(size);
#endif
  t.setPosition(sf::Vector2f(x, y));  // Vector2f overload exists in both versions
  t.setFillColor(c);
  w.draw(t);
}

void Gui::fillRect(sf::RenderWindow& w, float x, float y, float bw, float bh, sf::Color c) {
  if (bw <= 0 || bh <= 0) return;
  sf::RectangleShape r(sf::Vector2f(bw, bh));
  r.setPosition(sf::Vector2f(x, y));  // Vector2f overload exists in both versions
  r.setFillColor(c);
  w.draw(r);
}

int Gui::hitTest(int x, int y, const Scheduler& s) const {
  for (int i = 0; i < kButtonCount; i++) {
    const BtnRect& b = kButtons[i];
    if (b.id == BTN_AGING && s.getPolicy() != POLICY_PRIORITY) continue;
    if (x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h) return b.id;
  }
  return BTN_NONE;
}

void Gui::drawTopBar(sf::RenderWindow& w, const Scheduler& s, const AppState& st) {
  fillRect(w, 0, 0, 1280, 50, sf::Color(32, 34, 44));
  char label[24];
  for (int i = 0; i < kButtonCount; i++) {
    const BtnRect& b = kButtons[i];
    if (b.id == BTN_AGING && s.getPolicy() != POLICY_PRIORITY) continue;
    switch (b.id) {
      case BTN_START:
        snprintf(label, sizeof(label), "%s", st.running ? "Pause" : "Start");
        break;
      case BTN_STEP:
        snprintf(label, sizeof(label), "Step");
        break;
      case BTN_SPEED:
        snprintf(label, sizeof(label), "Speed: %s", kSpeedLabels[st.speedIdx]);
        break;
      case BTN_POLICY:
        snprintf(label, sizeof(label), "Policy: %s",
                 s.getPolicy() == POLICY_PRIORITY ? "Priority" : "FCFS");
        break;
      case BTN_AGING:
        snprintf(label, sizeof(label), "Aging: %s", st.agingOn ? "On" : "Off");
        break;
      case BTN_DATASET:
        snprintf(label, sizeof(label), "Dataset: %s", kDatasetLabels[st.datasetIdx]);
        break;
      case BTN_ADDJOB:
        snprintf(label, sizeof(label), "Add Random Job");
        break;
      case BTN_SAVE:
        snprintf(label, sizeof(label), "Save Report");
        break;
      default:
        snprintf(label, sizeof(label), "?");
        break;
    }
    fillRect(w, b.x, b.y, b.w, b.h, sf::Color(52, 58, 76));
    float tw = (float)strlen(label) * 8.0f;
    float tx = b.x + (b.w - tw) / 2;
    if (tx < b.x + 6) tx = b.x + 6;
    drawText(w, label, tx, b.y + 7, 14, panelFg());
  }
  // Tick counter and status line (Scheduler.lastMessage).
  char buf[160];
  snprintf(buf, sizeof(buf), "Tick: %d", s.tick());
  drawText(w, buf, 950, 8, 15, panelFg());
  snprintf(buf, sizeof(buf), "%s", s.lastMessage);
  drawText(w, buf, 945, 30, 11, dimFg());
}

void Gui::drawNodes(sf::RenderWindow& w, const Scheduler& s, const AppState&) {
  fillRect(w, kNodesX, kNodesY, kNodesW, kNodesH, panelBg());
  drawText(w, "Nodes", kNodesX + 8, kNodesY + 4, 14, panelFg());

  Node* nodes[64];
  int n = s.snapshotNodes(nodes, 64);
  Job* running[64];
  int nRun = s.snapshotRunning(running, 64);
  float innerX = kNodesX + 8;
  float innerW = kNodesW - 16;
  float top = kNodesY + 24;
  if (n == 0) return;
  float cardH = (kNodesH - 30) / n;
  char buf[96];
  for (int i = 0; i < n; i++) {
    Node* nd = nodes[i];
    float cy = top + i * cardH;
    fillRect(w, innerX, cy, innerW, cardH - 6, sf::Color(48, 53, 66));
    snprintf(buf, sizeof(buf), "%s", nd->name);
    drawText(w, buf, innerX + 8, cy + 4, 13, panelFg());

    int gpuUsed = nd->totalGPUs - nd->freeGPUs;
    int memUsed = nd->totalMem - nd->freeMem;
    double gpuPct = nd->totalGPUs > 0 ? (double)gpuUsed / nd->totalGPUs : 0.0;
    double memPct = nd->totalMem > 0 ? (double)memUsed / nd->totalMem : 0.0;
    float barX = innerX + 76;
    float barW = innerW - 86;

    snprintf(buf, sizeof(buf), "GPU %d/%d", gpuUsed, nd->totalGPUs);
    drawText(w, buf, innerX + 8, cy + 21, 11, dimFg());
    fillRect(w, barX, cy + 24, barW, 9, sf::Color(30, 32, 40));
    fillRect(w, barX, cy + 24, (float)(barW * gpuPct), 9, barColor(gpuPct));

    snprintf(buf, sizeof(buf), "MEM %d/%d", memUsed, nd->totalMem);
    drawText(w, buf, innerX + 8, cy + 37, 11, dimFg());
    fillRect(w, barX, cy + 40, barW, 9, sf::Color(30, 32, 40));
    fillRect(w, barX, cy + 40, (float)(barW * memPct), 9, barColor(memPct));

    // Up to four running job names on this node.
    float jy = cy + 54;
    int shown = 0;
    for (int k = 0; k < nRun && shown < 4; k++) {
      if (running[k]->nodeId == nd->id) {
        snprintf(buf, sizeof(buf), "- %s", running[k]->name);
        drawText(w, buf, innerX + 8, jy, 11, sf::Color(178, 220, 182));
        jy += 13;
        shown++;
      }
    }
  }
}

void Gui::drawQueues(sf::RenderWindow& w, const Scheduler& s, const AppState&) {
  fillRect(w, kQueuesX, kQueuesY, kQueuesW, kQueuesH, panelBg());
  drawText(w, "Queues", kQueuesX + 8, kQueuesY + 4, 14, panelFg());

  Job* pending[64];
  Job* waiting[64];
  Job* running[64];
  int nPend = s.snapshotPending(pending, 64);
  int nWait = s.snapshotWaitingDeps(waiting, 64);
  int nRun = s.snapshotRunning(running, 64);
  int totals[3] = {nPend, nWait, nRun};
  Job** lists[3] = {pending, waiting, running};
  const char* titles[3] = {"Pending", "Waiting on dependencies", "Running"};

  float sectionH = (kQueuesH - 30) / 3;
  char buf[128];
  for (int sec = 0; sec < 3; sec++) {
    float sy = kQueuesY + 24 + sec * sectionH;
    snprintf(buf, sizeof(buf), "%s (%d)", titles[sec], totals[sec]);
    drawText(w, buf, kQueuesX + 8, sy, 13, panelFg());
    int shown = totals[sec] < 8 ? totals[sec] : 8;
    for (int i = 0; i < shown; i++) {
      Job* j = lists[sec][i];
      if (sec == 2) {
        int left = j->endTick - s.tick();
        if (left < 0) left = 0;
        snprintf(buf, sizeof(buf), "%d %s  gpus %d  left %d", j->id, j->name, j->gpus, left);
      } else {
        snprintf(buf, sizeof(buf), "%d %s  gpus %d  pri %d", j->id, j->name, j->gpus,
                 j->effPriority);
      }
      drawText(w, buf, kQueuesX + 16, sy + 17 + i * 12, 11, dimFg());
    }
    if (totals[sec] > 8) {
      snprintf(buf, sizeof(buf), "plus %d more", totals[sec] - 8);
      drawText(w, buf, kQueuesX + 16, sy + 17 + 8 * 12, 11, dimFg());
    }
  }
}

void Gui::drawMetrics(sf::RenderWindow& w, const Scheduler& s, const AppState&) {
  fillRect(w, kMetricsX, kMetricsY, kMetricsW, kMetricsH, panelBg());
  drawText(w, "Metrics", kMetricsX + 8, kMetricsY + 4, 14, panelFg());

  Metrics m = s.metrics();
  char buf[96];
  snprintf(buf, sizeof(buf), "Average wait: %.2f", m.avgWait);
  drawText(w, buf, kMetricsX + 12, kMetricsY + 34, 15, panelFg());
  snprintf(buf, sizeof(buf), "Average turnaround: %.2f", m.avgTurnaround);
  drawText(w, buf, kMetricsX + 12, kMetricsY + 62, 15, panelFg());
  snprintf(buf, sizeof(buf), "GPU utilization: %.1f%%", m.gpuUtilPct);
  drawText(w, buf, kMetricsX + 12, kMetricsY + 90, 15, panelFg());
  snprintf(buf, sizeof(buf), "Makespan: %d", m.makespan);
  drawText(w, buf, kMetricsX + 12, kMetricsY + 118, 15, panelFg());
  snprintf(buf, sizeof(buf), "Jobs done: %d / %d", m.done, m.total);
  drawText(w, buf, kMetricsX + 12, kMetricsY + 146, 15, panelFg());
  snprintf(buf, sizeof(buf), "Rejected: %d", m.rejected);
  drawText(w, buf, kMetricsX + 12, kMetricsY + 174, 15, panelFg());

  if (s.isFinished() && m.total > 0) {
    fillRect(w, kMetricsX + 12, kMetricsY + 220, kMetricsW - 24, 44, sf::Color(44, 96, 60));
    drawText(w, "ALL JOBS FINISHED", kMetricsX + 40, kMetricsY + 232, 20,
             sf::Color(180, 255, 200));
  }
}

void Gui::drawGantt(sf::RenderWindow& w, const Scheduler& s, const AppState&) {
  fillRect(w, kGanttX, kGanttY, kGanttW, kGanttH, panelBg());
  drawText(w, "Gantt", kGanttX + 8, kGanttY + 4, 14, panelFg());

  Node* nodes[64];
  int n = s.snapshotNodes(nodes, 64);
  // Stable rows: sort the snapshot copy by node id (display-only).
  for (int i = 1; i < n; i++) {
    Node* key = nodes[i];
    int k = i - 1;
    while (k >= 0 && nodes[k]->id > key->id) {
      nodes[k + 1] = nodes[k];
      k--;
    }
    nodes[k + 1] = key;
  }

  float labelW = 80;
  float x0 = kGanttX + labelW;
  float chartW = kGanttW - labelW - 10;
  int now = s.tick();
  double denom = now + 5 > 20 ? now + 5 : 20;  // pixels per tick = chartW / denom
  double scale = chartW / denom;
  float rowTop = kGanttY + 24;
  float axisH = 14;
  float rowH = n > 0 ? (kGanttH - 24 - axisH) / n : 0;
  char buf[64];

  // One rectangle per job on its node's row; finished jobs solid, running lighter.
  Job* running[64];
  int nRun = s.snapshotRunning(running, 64);

  // finished jobs first
  const Queue<Job*>& log = s.completedLog();
  for (int pass = 0; pass < 2; pass++) {
    int count = pass == 0 ? log.size() : nRun;
    for (int i = 0; i < count; i++) {
      Job* j = nullptr;
      if (pass == 0) {
        if (!log.at(i, j)) continue;
      } else {
        j = running[i];
      }
      int row = -1;
      for (int r = 0; r < n; r++) {
        if (nodes[r]->id == j->nodeId) row = r;
      }
      if (row < 0) continue;
      float bx = x0 + (float)(j->startTick * scale);
      float bw = (float)((j->endTick - j->startTick) * scale);
      if (bw < 2) bw = 2;
      if (bx + bw > x0 + chartW) bw = x0 + chartW - bx;
      if (bw <= 0) continue;
      float by = rowTop + row * rowH;
      sf::Color c = jobColor(j->id);
      if (pass == 1) c = lighter(c);
      fillRect(w, bx, by + 2, bw, rowH - 4, c);
      if (bw >= 24) {
        snprintf(buf, sizeof(buf), "%d", j->id);
        drawText(w, buf, bx + 3, by + (rowH - 12) / 2, 11, sf::Color(25, 25, 30));
      }
    }
  }

  // Node row labels and separators.
  for (int r = 0; r < n; r++) {
    float by = rowTop + r * rowH;
    snprintf(buf, sizeof(buf), "%s", nodes[r]->name);
    drawText(w, buf, kGanttX + 6, by + (rowH - 12) / 2, 11, dimFg());
    fillRect(w, x0, by + rowH - 1, chartW, 1, sf::Color(54, 58, 70));
  }

  // Vertical line at the current tick.
  float nowX = x0 + (float)(now * scale);
  fillRect(w, nowX, rowTop, 1, n * rowH, sf::Color(250, 250, 255));

  // Time axis labels under the rows.
  float axisY = rowTop + n * rowH + 1;
  int step = (int)(denom / 10) + 1;
  if (step < 1) step = 1;
  for (int t = 0; t <= (int)denom; t += step) {
    float tx = x0 + (float)(t * scale);
    if (tx > x0 + chartW) break;
    snprintf(buf, sizeof(buf), "%d", t);
    drawText(w, buf, tx, axisY, 10, dimFg());
  }
}

void Gui::drawAll(sf::RenderWindow& window, const Scheduler& s, const AppState& st) {
  drawTopBar(window, s, st);
  drawNodes(window, s, st);
  drawQueues(window, s, st);
  drawMetrics(window, s, st);
  drawGantt(window, s, st);
}
