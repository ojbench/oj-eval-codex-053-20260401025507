#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include "regex.hpp"

static bool is_number(const std::string &s) {
  if (s.empty()) return false;
  for (char c : s) if (c < '0' || c > '9') return false;
  return true;
}

int main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);

  std::vector<std::string> lines;
  std::string line;
  while (std::getline(std::cin, line)) {
    // trim carriage
    if (!line.empty() && line.back()=='\r') line.pop_back();
    lines.push_back(line);
  }
  if (lines.empty()) return 0;
  std::string pattern = lines[0];

  std::vector<std::string> queries;
  if (lines.size() >= 2 && is_number(lines[1])) {
    int m = std::stoi(lines[1]);
    for (size_t i = 2; i < lines.size() && (int)queries.size() < m; ++i) {
      if (!lines[i].empty()) queries.push_back(lines[i]);
    }
  } else {
    for (size_t i = 1; i < lines.size(); ++i) {
      if (!lines[i].empty()) queries.push_back(lines[i]);
    }
  }

  Grammar::RegexChecker checker(pattern);
  for (const auto &q : queries) {
    bool ok = checker.Check(q);
    std::cout << (ok ? "YES" : "NO") << "\n";
  }

  return 0;
}
