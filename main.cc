// Safe C++ note: compiled with `safec++ -fsyntax-only` (see safe-c-check.sh);
// global streams are refused, so input uses std::getline and output fputs.
#include <cstdio>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

#include "markus.h"

namespace {

void PrintUsage(const std::string& program_name) {
  std::fputs("Usage: ", stderr);
  std::fputs(program_name.c_str(), stderr);
  std::fputs(" [--ast] [--stream] [--safe] [--unsafe] [-e <ext> ...]\n",
             stderr);
  std::fputs("\n", stderr);
  std::fputs("Reads markdown from stdin and outputs HTML to stdout.\n",
             stderr);
  std::fputs("\n", stderr);
  std::fputs("Options:\n", stderr);
  std::fputs("  --ast      Print the AST instead of HTML output\n", stderr);
  std::fputs(
      "  --stream   Stream HTML output as blocks are parsed "
      "(progressive rendering)\n",
      stderr);
  std::fputs(
      "  --safe     Omit raw HTML and dangerous URLs "
      "(javascript:, ...), like cmark's default\n",
      stderr);
  std::fputs(
      "  --unsafe   Accept (and render) raw HTML (the default; "
      "accepted for cmark compatibility)\n",
      stderr);
  std::fputs(
      "  -e <ext>   Enable a GFM extension (table, autolink, "
      "strikethrough, tasklist, tagfilter, latexmath)\n",
      stderr);
  std::fputs("  --help     Show this help message\n", stderr);
}

// Read all of stdin, preserving the exact bytes. getline sets eofbit exactly
// when the stored line is the final unterminated one; that tells us whether
// to append a trailing newline.
std::string ReadStdin() {
  std::string result;
  std::string line;
  bool got_any = false;
  bool ends_with_newline = false;
  while (std::getline(std::cin, line)) {
    if (got_any) result += '\n';
    result += line;
    got_any = true;
    ends_with_newline = !std::cin.eof();
  }
  if (got_any && ends_with_newline) result += '\n';
  return result;
}

}  // namespace

int main(int argc, char* argv[]) {
#ifdef _WIN32
  _setmode(_fileno(stdout), _O_BINARY);
  _setmode(_fileno(stdin), _O_BINARY);
#endif

  bool ast_mode = false;
  bool stream_mode = false;
  markus::Options options;

  // Safe C++ allows building a vector<string> from argv.
  std::vector<std::string> args(argv, argv + argc);

  for (int i = 1; i < argc; ++i) {
    const std::string& arg = args[i];
    if (arg == "--help" || arg == "-h") {
      PrintUsage(args[0]);
      return 0;
    }
    if (arg == "--ast") {
      ast_mode = true;
    } else if (arg == "--stream") {
      stream_mode = true;
    } else if (arg == "--safe") {
      options.safe = true;
    } else if (arg == "--unsafe") {
      // Raw HTML is passed through by default; the flag is accepted for
      // cmark/cmark-gfm compatibility (and undoes an earlier --safe).
      options.safe = false;
    } else if (arg == "-e") {
      if (i + 1 < argc) {
        std::string ext = args[i + 1];
        if (ext == "table") {
          options.enable_tables = true;
        } else if (ext == "autolink") {
          options.enable_autolink = true;
        } else if (ext == "strikethrough") {
          options.enable_strikethrough = true;
        } else if (ext == "tasklist") {
          options.enable_tasklist = true;
        } else if (ext == "tagfilter") {
          options.enable_tagfilter = true;
        } else if (ext == "latexmath") {
          options.enable_latex_math = true;
        }
      }
      ++i;  // Consume the extension name.
    }
  }

  if (stream_mode) {
    // Read stdin incrementally and emit HTML as blocks finalize, so the flag
    // exercises the progressive path even for piped input.
    markus::StreamingMarkdownParser parser(options);
    parser.setOutputCallback([](std::string_view html) {
      // html is NUL-free rendered HTML; fputs is Safe-C++-allowed for a
      // string-literal-or-c_str pointer.
      std::fputs(std::string(html).c_str(), stdout);
      std::fflush(stdout);
    });
    // Safe C++ reads stdin only via std::getline; the newline is re-fed for
    // every line except the final unterminated one (eofbit set).
    std::string line;
    try {
      while (std::getline(std::cin, line)) {
        parser.Feed(line);
        if (!std::cin.eof()) parser.Feed("\n");
      }
      parser.Flush();
    } catch (const std::length_error& e) {
      std::fputs(e.what(), stderr);
      std::fputs("\n", stderr);
      return 1;
    }
    return 0;
  }

  std::string markdown = ReadStdin();

  // fputs stops at the first NUL; markus output is NUL-free, so c_str() works.
  if (ast_mode) {
    markus::Document doc = markus::Parse(markdown, options);
    std::fputs(markus::DebugAst(doc).c_str(), stdout);
  } else {
    std::fputs(markus::MarkdownToHtml(markdown, options).c_str(), stdout);
  }

  return 0;
}
