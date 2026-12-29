// Shared helpers for the OTB fuzz harnesses.
#pragma once
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "otbLogger.h"

// Quiet OTB's logger (stdout floods otherwise); constant for the whole run.
inline void QuietOtb()
{
  otb::Logger::Instance()->SetPriorityLevel(itk::LoggerBaseEnums::PriorityLevel::CRITICAL);
}

// A per-process scratch directory under $TMPDIR (fallback /tmp), removed on destruction.
struct ScratchDir
{
  std::filesystem::path path;
  ScratchDir()
  {
    const char* t = std::getenv("TMPDIR");
    std::string tmpl = std::string((t && *t) ? t : "/tmp") + "/otbfuzzXXXXXX";
    std::vector<char> buf(tmpl.begin(), tmpl.end());
    buf.push_back('\0');
    if (mkdtemp(buf.data()))
      path = buf.data();
  }
  ~ScratchDir()
  {
    std::error_code ec;
    if (!path.empty())
      std::filesystem::remove_all(path, ec);
  }
};

inline void WriteFile(const std::filesystem::path& p, const std::string& content)
{
  std::error_code ec;
  std::filesystem::create_directories(p.parent_path(), ec);
  std::ofstream f(p, std::ios::binary);
  f.write(content.data(), static_cast<std::streamsize>(content.size()));
}

// Split on the literal separator "\n@@@@\n" (seeds are plain concatenated text files).
inline std::vector<std::string> SplitSections(const uint8_t* data, size_t size, size_t maxParts)
{
  static const std::string sep = "\n@@@@\n";
  std::string all(reinterpret_cast<const char*>(data), size);
  std::vector<std::string> parts;
  size_t pos = 0;
  while (parts.size() + 1 < maxParts)
  {
    size_t n = all.find(sep, pos);
    if (n == std::string::npos)
      break;
    parts.push_back(all.substr(pos, n - pos));
    pos = n + sep.size();
  }
  parts.push_back(all.substr(pos));
  parts.resize(maxParts);
  return parts;
}
