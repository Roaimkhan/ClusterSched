#pragma once

#include <cstdio>

#include "../src/Scheduler.h"

// FileIO.h - every piece of file I/O: line reading, parsing, report writing.

// Reads the next non-blank, non-comment line into buf; false at EOF. O(line length).
bool fileNextDataLine(FILE* f, char* buf, int cap);

// Parses "name gpus memGB" into out; false when malformed. O(1).
bool fileParseNode(const char* line, Node* out);

// Parses one job line into out and copies the deps text; false when malformed. O(deps).
bool fileParseJob(const char* line, Job* out, char* depsOut, int depsCap);

// Writes report.txt: policy, metrics summary, one row per job sorted by id. O(n^2) sort.
bool fileWriteReportTxt(const char* path, const char* policyName, const Metrics& m,
                        Job** rows, int n, const HashTable<Node*>& nodes);

// Writes report.csv: header line plus one row per job sorted by id. O(n^2) sort.
bool fileWriteReportCsv(const char* path, Job** rows, int n, const HashTable<Node*>& nodes);
