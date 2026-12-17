#include "registry.h"

namespace verbalis::languages {

// Each language's folder defines its instance; add a language here.
// clang-format off
namespace ar { const Language& language(); }
namespace cs { const Language& language(); }
namespace da { const Language& language(); }
namespace de { const Language& language(); }
namespace el { const Language& language(); }
namespace en { const Language& language(); }
namespace es { const Language& language(); }
namespace fi { const Language& language(); }
namespace fr { const Language& language(); }
namespace hi { const Language& language(); }
namespace hu { const Language& language(); }
namespace id { const Language& language(); }
namespace is { const Language& language(); }
namespace it { const Language& language(); }
namespace ja { const Language& language(); }
namespace ko { const Language& language(); }
namespace nb { const Language& language(); }
namespace nl { const Language& language(); }
namespace pl { const Language& language(); }
namespace pt { const Language& language(); }
namespace ro { const Language& language(); }
namespace sk { const Language& language(); }
namespace sv { const Language& language(); }
namespace tr { const Language& language(); }
namespace zh { const Language& language(); }
// clang-format on

namespace {
struct Entry {
  const char* code;
  const Language& (*language)();
};

const Entry kLanguages[] = {
    {"ar", ar::language}, {"cs", cs::language},    {"da", da::language},    {"de", de::language}, {"el", el::language},
    {"en", en::language}, {"en-gb", en::language}, {"en-us", en::language}, {"es", es::language}, {"fi", fi::language},
    {"fr", fr::language}, {"hi", hi::language},    {"hu", hu::language},    {"id", id::language}, {"is", is::language},
    {"it", it::language}, {"ja", ja::language},    {"ko", ko::language},    {"nb", nb::language}, {"nl", nl::language},
    {"pl", pl::language}, {"pt", pt::language},    {"ro", ro::language},    {"sk", sk::language}, {"sv", sv::language},
    {"tr", tr::language}, {"zh", zh::language},
};
} // namespace

const Language* find(std::string_view code) {
  for (const auto& entry : kLanguages) {
    if (code == entry.code) {
      return &entry.language();
    }
  }
  return nullptr;
}

const std::vector<std::string>& codes() {
  static const std::vector<std::string> codes = [] {
    std::vector<std::string> result;
    for (const auto& entry : kLanguages) {
      result.emplace_back(entry.code);
    }
    return result;
  }();
  return codes;
}

} // namespace verbalis::languages
