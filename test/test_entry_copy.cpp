#include "../vendor/FS.hpp"

#include <type_traits>

static_assert(!std::is_copy_constructible<FS::Entry>::value, "Entry owns its children");
static_assert(!std::is_copy_assignable<FS::Entry>::value, "Entry owns its children");
static_assert(!std::is_move_constructible<FS::Entry>::value, "Entry owns its children");
static_assert(!std::is_copy_constructible<FS::Match>::value, "Match owns its tree");

int main(int argc, char** argv)
{
  FS::Root a("/a"), b("/b");
  if (!(a < b) || (b < a) || argc != 2) return 1;
  FS::Match matcher(argv[1]);
  const std::vector<FS::Entry*> matches = matcher.getMatches();
  return matches.size() != 2 ||
    matches[0]->getName() != "lib1.scss" ||
    matches[1]->getName() != "lib2.scss";
}
