// Minimal translation unit that exercises markus.h, to be checked with
// safec++ -fsafe-cxx -fsyntax-only.
#include "markus.h"

#include <cstdio>
#include <string>

int main() {
  markus::Options options;
  options.enable_tables = true;
  options.enable_strikethrough = true;
  markus::Document doc =
      markus::Parse("# Hello *world*\n\n| a | b |\n|---|---|\n| 1 | 2 |\n",
                    options);
  std::string html = markus::RenderHtml(doc);
  std::fputs(html.c_str(), stdout);
  return html.empty() ? 1 : 0;
}
