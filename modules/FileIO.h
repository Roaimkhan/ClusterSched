#pragma once

#include <cstdio>

#include "../src/Scheduler.h"

bool fileNextDataLine(FILE* f, char* buf, int cap);

bool fileParseNode(const char* line, Node* out);

bool fileParseJob(const char* line, Job* out, char* depsOut, int depsCap);

bool fileWriteReportTxt(const char* path, const char* policyName, const Metrics& m,
                        Job** rows, int n, const HashTable<Node*>& nodes);

bool fileWriteReportCsv(const char* path, Job** rows, int n, const HashTable<Node*>& nodes);
