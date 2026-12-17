#include "version_util.h"

#include <cctype>
#include <vector>

namespace colorcore {

namespace {

bool parts(std::string v, std::vector<long> &out) {
  out.clear();
  if (!v.empty() && (v[0] == 'v' || v[0] == 'V')) v.erase(0, 1);
  if (v.empty()) return false;
  long cur = 0;
  bool digit = false;
  for (char c : v) {
    if (std::isdigit(static_cast<unsigned char>(c))) {
      cur = cur * 10 + (c - '0');
      digit = true;
      if (cur > 1000000) return false;
    } else if (c == '.' && digit) {
      out.push_back(cur);
      cur = 0;
      digit = false;
    } else {
      return false;  // pre-release, build metadata, git hash...
    }
  }
  if (!digit) return false;
  out.push_back(cur);
  return out.size() == 3;
}

}  // namespace

bool is_release(const std::string &v) {
  std::vector<long> p;
  return parts(v, p);
}

int compare_versions(const std::string &a, const std::string &b) {
  std::vector<long> pa, pb;
  const bool ra = parts(a, pa), rb = parts(b, pb);
  if (!ra || !rb) return ra - rb;
  for (size_t i = 0; i < 3; ++i) {
    if (pa[i] != pb[i]) return pa[i] < pb[i] ? -1 : 1;
  }
  return 0;
}

}  // namespace colorcore
