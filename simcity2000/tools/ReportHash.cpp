#include "tools/ReportHash.h"
#ifdef WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <bcrypt.h>
#else
#include <openssl/evp.h>
#endif
#include <algorithm>
#include <array>
#include <fstream>
#include <limits>

namespace sc2k::tools {
namespace {
class Hash {
public:
    Hash() = default;
    Hash(const Hash&) = delete;
    Hash& operator=(const Hash&) = delete;
#ifdef WIN32
    ~Hash() {
        if (hash_) BCryptDestroyHash(hash_);
        if (algorithm_) BCryptCloseAlgorithmProvider(algorithm_, 0);
    }
    bool Start(std::string& error) {
        if (BCryptOpenAlgorithmProvider(&algorithm_, BCRYPT_SHA256_ALGORITHM, nullptr, 0) < 0) {
            error = "cannot open SHA-256 provider"; return false;
        }
        // Windows7+ owns the hash object allocation until DestroyHash.
        if (BCryptCreateHash(algorithm_, &hash_, nullptr, 0, nullptr, 0, 0) < 0) {
            error = "cannot create SHA-256 hash"; return false;
        }
        return true;
    }
    bool Append(const std::uint8_t* bytes, std::size_t size, std::string& error) {
        while (size) {
            const auto count = static_cast<ULONG>((std::min)(size,
                static_cast<std::size_t>((std::numeric_limits<ULONG>::max)())));
            // CNG takes a mutable pointer but documents the input as unmodified.
            if (BCryptHashData(hash_, const_cast<PUCHAR>(bytes), count, 0) < 0) {
                error = "cannot append SHA-256 input"; return false;
            }
            bytes += count; size -= count;
        }
        return true;
    }
#else
    ~Hash() { EVP_MD_CTX_free(context_); }
    bool Start(std::string& error) {
        if (context_ && EVP_DigestInit_ex(context_, EVP_sha256(), nullptr) == 1) return true;
        error = "cannot initialize SHA-256"; return false;
    }
    bool Append(const std::uint8_t* bytes, std::size_t size, std::string& error) {
        if (!size || EVP_DigestUpdate(context_, bytes, size) == 1) return true;
        error = "cannot append SHA-256 input"; return false;
    }
#endif
    std::optional<std::string> Finish(std::string& error) {
        std::array<std::uint8_t,32> digest{};
#ifdef WIN32
        if (BCryptFinishHash(hash_, digest.data(), static_cast<ULONG>(digest.size()), 0) < 0) {
#else
        if (EVP_DigestFinal_ex(context_, digest.data(), nullptr) != 1) {
#endif
            error = "cannot finish SHA-256 hash"; return std::nullopt;
        }
        static constexpr char hex[] = "0123456789abcdef";
        std::string output; output.reserve(64);
        for (auto value : digest) { output.push_back(hex[value >> 4]); output.push_back(hex[value & 15]); }
        error.clear(); return output;
    }
private:
#ifdef WIN32
    BCRYPT_ALG_HANDLE algorithm_ = nullptr;
    BCRYPT_HASH_HANDLE hash_ = nullptr;
#else
    EVP_MD_CTX* context_ = EVP_MD_CTX_new();
#endif
};
} // namespace
std::optional<std::string> Sha256(const CanonicalBytes& bytes, std::string& error)
{
    Hash hash;
    if (!hash.Start(error) || !hash.Append(bytes.data(), bytes.size(), error)) return std::nullopt;
    return hash.Finish(error);
}
std::optional<std::string> Sha256File(const std::filesystem::path& path, std::string& error)
{
    std::ifstream file(path, std::ios::binary);
    if (!file) { error = "cannot open SHA-256 input file"; return std::nullopt; }
    Hash hash;
    if (!hash.Start(error)) return std::nullopt;
    std::array<std::uint8_t,65536> buffer{};
    for (;;) {
        file.read(reinterpret_cast<char*>(buffer.data()), static_cast<std::streamsize>(buffer.size()));
        if (file.bad() || (file.fail() && !file.eof())) {
            error = "cannot read SHA-256 input file"; return std::nullopt;
        }
        if (!hash.Append(buffer.data(), static_cast<std::size_t>(file.gcount()), error)) return std::nullopt;
        if (file.eof()) break;
    }
    return hash.Finish(error);
}
} // namespace sc2k::tools
