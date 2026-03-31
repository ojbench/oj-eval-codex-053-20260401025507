#pragma once
#include <queue>
#include <string>
#include <unordered_set>
#include <vector>

namespace Grammar {
class NFA;
NFA MakeStar(const char &character);
NFA MakePlus(const char &character);
NFA MakeQuestion(const char &character);
NFA Concatenate(const NFA &nfa1, const NFA &nfa2);
NFA Union(const NFA &nfa1, const NFA &nfa2);
NFA MakeSimple(const char &character);

enum class TransitionType { Epsilon, a, b };
struct Transition {
  TransitionType type;
  int to;
  Transition(TransitionType type, int to) : type(type), to(to) {}
};
class NFA {
private:
  int start;
  std::unordered_set<int> ends;
  std::vector<std::vector<Transition>> transitions;

public:
  NFA() = default;
  ~NFA() = default;

  std::unordered_set<int> GetEpsilonClosure(std::unordered_set<int> states) const {
    std::unordered_set<int> closure;
    std::queue<int> queue;
    for (const auto &state : states) {
      if (closure.find(state) != closure.end())
        continue;
      queue.push(state);
      closure.insert(state);
    }
    while (!queue.empty()) {
      int current = queue.front();
      queue.pop();
      if (current < 0 || current >= (int)transitions.size()) continue;
      for (const auto &transition : transitions[current]) {
        if (transition.type == TransitionType::Epsilon) {
          if (closure.find(transition.to) == closure.end()) {
            queue.push(transition.to);
            closure.insert(transition.to);
          }
        }
      }
    }
    return closure;
  }

  std::unordered_set<int> Advance(std::unordered_set<int> current_states,
                                  char character) const {
    std::unordered_set<int> next;
    // Epsilon-closure of current states
    auto closure = GetEpsilonClosure(current_states);
    // Move on matching character
    TransitionType matchType = (character == 'a') ? TransitionType::a : TransitionType::b;
    for (int s : closure) {
      if (s < 0 || s >= (int)transitions.size()) continue;
      for (const auto &tr : transitions[s]) {
        if (tr.type == matchType) {
          next.insert(tr.to);
        }
      }
    }
    // Epsilon-closure of next states
    return GetEpsilonClosure(next);
  }

  bool IsAccepted(int state) const { return ends.find(state) != ends.end(); }

  int GetStart() const { return start; }

  friend NFA MakeStar(const char &character);
  friend NFA MakePlus(const char &character);
  friend NFA MakeQuestion(const char &character);
  friend NFA MakeSimple(const char &character);
  friend NFA Concatenate(const NFA &nfa1, const NFA &nfa2);
  friend NFA Union(const NFA &nfa1, const NFA &nfa2);
};

// Helper removed: access sizes directly within friend functions

NFA MakeStar(const char &character) {
  NFA nfa;
  nfa.start = 0;
  nfa.ends.insert(0);
  nfa.transitions.resize(1);
  if (character == 'a') {
    nfa.transitions[0].push_back({TransitionType::a, 0});
  } else {
    nfa.transitions[0].push_back({TransitionType::b, 0});
  }
  return nfa;
}

NFA MakePlus(const char &character) {
  NFA nfa;
  nfa.start = 0;
  nfa.ends.clear();
  nfa.ends.insert(1);
  nfa.transitions.resize(2);
  if (character == 'a') {
    nfa.transitions[0].push_back({TransitionType::a, 1});
    nfa.transitions[1].push_back({TransitionType::a, 1});
  } else {
    nfa.transitions[0].push_back({TransitionType::b, 1});
    nfa.transitions[1].push_back({TransitionType::b, 1});
  }
  return nfa;
}

NFA MakeQuestion(const char &character) {
  NFA nfa;
  nfa.start = 0;
  nfa.ends.clear();
  nfa.ends.insert(1);
  nfa.transitions.resize(2);
  // epsilon allow zero occurrence
  nfa.transitions[0].push_back({TransitionType::Epsilon, 1});
  if (character == 'a') {
    nfa.transitions[0].push_back({TransitionType::a, 1});
  } else {
    nfa.transitions[0].push_back({TransitionType::b, 1});
  }
  return nfa;
}

NFA Concatenate(const NFA &nfa1, const NFA &nfa2) {
  NFA res;
  int n1 = static_cast<int>(nfa1.transitions.size());
  int n2 = static_cast<int>(nfa2.transitions.size());
  res.transitions.clear();
  res.transitions.resize(n1 + n2);
  // copy nfa1
  for (int i = 0; i < n1; ++i) {
    res.transitions[i] = nfa1.transitions[i];
  }
  // copy nfa2 with offset
  for (int i = 0; i < n2; ++i) {
    std::vector<Transition> vec;
    vec.reserve(nfa2.transitions[i].size());
    for (const auto &tr : nfa2.transitions[i]) {
      vec.emplace_back(tr.type, tr.to + n1);
    }
    res.transitions[i + n1] = std::move(vec);
  }
  res.start = nfa1.start;
  // epsilon from each end of nfa1 to start of nfa2
  int nfa2Start = nfa2.start + n1;
  for (int e : nfa1.ends) {
    if (e >= 0 && e < (int)res.transitions.size()) {
      res.transitions[e].push_back({TransitionType::Epsilon, nfa2Start});
    }
  }
  // ends are ends of nfa2 (offset)
  res.ends.clear();
  for (int e : nfa2.ends) res.ends.insert(e + n1);
  return res;
}

NFA Union(const NFA &nfa1, const NFA &nfa2) {
  NFA res;
  int n1 = static_cast<int>(nfa1.transitions.size());
  int n2 = static_cast<int>(nfa2.transitions.size());
  // new start at 0, shift others by 1
  res.transitions.resize(1 + n1 + n2);
  res.start = 0;
  // epsilon from new start to both starts
  res.transitions[0].push_back({TransitionType::Epsilon, 1 + nfa1.start});
  res.transitions[0].push_back({TransitionType::Epsilon, 1 + nfa2.start + n1});
  // copy nfa1
  for (int i = 0; i < n1; ++i) {
    std::vector<Transition> vec;
    vec.reserve(nfa1.transitions[i].size());
    for (const auto &tr : nfa1.transitions[i]) {
      vec.emplace_back(tr.type, tr.to + 1);
    }
    res.transitions[1 + i] = std::move(vec);
  }
  // copy nfa2
  for (int i = 0; i < n2; ++i) {
    std::vector<Transition> vec;
    vec.reserve(nfa2.transitions[i].size());
    for (const auto &tr : nfa2.transitions[i]) {
      vec.emplace_back(tr.type, tr.to + 1 + n1);
    }
    res.transitions[1 + n1 + i] = std::move(vec);
  }
  // ends are union of both ends with shift
  res.ends.clear();
  for (int e : nfa1.ends) res.ends.insert(1 + e);
  for (int e : nfa2.ends) res.ends.insert(1 + n1 + e);
  return res;
}

NFA MakeSimple(const char &character) {
  NFA nfa;
  nfa.start = 0;
  nfa.ends.clear();
  nfa.ends.insert(1);
  nfa.transitions.resize(2);
  if (character == 'a') {
    nfa.transitions[0].push_back({TransitionType::a, 1});
  } else {
    nfa.transitions[0].push_back({TransitionType::b, 1});
  }
  return nfa;
}

class RegexChecker {
private:
  NFA nfa;

  static NFA BuildTerm(const std::string &term) {
    bool first = true;
    NFA acc;
    for (size_t i = 0; i < term.size(); ++i) {
      char c = term[i];
      if (c != 'a' && c != 'b') continue; // ignore unexpected
      NFA unit;
      char op = 0;
      if (i + 1 < term.size() && (term[i + 1] == '+' || term[i + 1] == '*' || term[i + 1] == '?')) {
        op = term[i + 1];
      }
      if (op == '+') {
        unit = MakePlus(c);
        ++i;
      } else if (op == '*') {
        unit = MakeStar(c);
        ++i;
      } else if (op == '?') {
        unit = MakeQuestion(c);
        ++i;
      } else {
        unit = MakeSimple(c);
      }
      if (first) {
        acc = unit;
        first = false;
      } else {
        acc = Concatenate(acc, unit);
      }
    }
    // If term is empty, leave acc default; caller should avoid empty terms
    return acc;
  }

  static std::vector<std::string> SplitUnion(const std::string &regex) {
    std::vector<std::string> parts;
    std::string cur;
    for (char ch : regex) {
      if (ch == '|') {
        parts.push_back(cur);
        cur.clear();
      } else {
        cur.push_back(ch);
      }
    }
    parts.push_back(cur);
    return parts;
  }

public:
  bool Check(const std::string &str) const {
    std::unordered_set<int> cur{nfa.GetStart()};
    for (char ch : str) {
      if (ch != 'a' && ch != 'b') {
        // Invalid characters cannot be consumed; reject
        return false;
      }
      cur = nfa.Advance(cur, ch);
      if (cur.empty()) return false; // early exit
    }
    // Final epsilon-closure acceptance
    {
      auto ec = nfa.GetEpsilonClosure(cur);
      for (int s : ec) if (nfa.IsAccepted(s)) return true;
    }
    return false;
  }

  RegexChecker(const std::string &regex) {
    auto parts = SplitUnion(regex);
    // Assume non-empty regex as per problem statement
    NFA acc = BuildTerm(parts[0]);
    for (size_t i = 1; i < parts.size(); ++i) {
      NFA rhs = BuildTerm(parts[i]);
      acc = Union(acc, rhs);
    }
    nfa = acc;
  }
};

} // namespace Grammar
