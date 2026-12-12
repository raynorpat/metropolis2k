#pragma once
#include "tools/CanonicalEncoding.h"
#include <filesystem>
#include <optional>
#include <string>
namespace sc2k::tools {
// Lowercase SHA-256. Failures return no digest and a nonempty error.
std::optional<std::string> Sha256(const CanonicalBytes& bytes, std::string& error);
std::optional<std::string> Sha256File(const std::filesystem::path& path, std::string& error);
} // namespace sc2k::tools
