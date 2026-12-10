#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace sc2k::data {

struct TextBankError
{
    // Offset within the index file or the data file, depending on the message.
    std::size_t offset = 0;
    std::string message;

    // Human-readable form suitable for AfxMessageBox.
    std::string Format() const;
};

struct TextEntry
{
    std::uint32_t id = 0;
    // Raw bytes from TEXT_USA.DAT. The original game copies the whole span and
    // then appends its own NUL, so embedded NUL bytes are preserved here.
    std::string text;
};

struct TextLookup
{
    bool found = false;
    std::string_view text;

    explicit operator bool() const noexcept { return found; }
};

struct TextBankResult
{
    bool ok = false;
    std::size_t indexSize = 0;
    std::size_t dataSize = 0;
    std::vector<TextEntry> entries; // index order, including duplicate IDs
    TextBankError error;

    // Looks a text ID up the way 0x004248BA does: a linear scan that stops at
    // the first matching index record.
    TextLookup GetText(std::uint32_t id) const;

    explicit operator bool() const noexcept { return ok; }
};

// Loads a Win95 TEXT_USA.IDX / TEXT_USA.DAT pair. TEXT_USA.IDX is a sequence
// of little-endian (id u32, data offset u32) records; each text runs from its
// stored offset to the next record's offset, and the last text runs to EOF.
// The index is validated in full before any text is returned, so a truncated
// file or bad offset fails the whole load without a partial bank.
class TextBank
{
public:
    static TextBankResult Load(const std::filesystem::path& indexPath,
                               const std::filesystem::path& dataPath);
};

} // namespace sc2k::data
