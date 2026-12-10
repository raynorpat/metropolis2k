#include "data/TextBank.h"

#include <cstdint>
#include <exception>
#include <fstream>
#include <limits>
#include <sstream>
#include <utility>

namespace sc2k::data {

namespace {

constexpr std::size_t kRecordSize = 8;

std::uint32_t ReadLe32(const std::vector<std::uint8_t>& bytes,
                       std::size_t offset)
{
    return static_cast<std::uint32_t>(bytes[offset]) |
           (static_cast<std::uint32_t>(bytes[offset + 1]) << 8) |
           (static_cast<std::uint32_t>(bytes[offset + 2]) << 16) |
           (static_cast<std::uint32_t>(bytes[offset + 3]) << 24);
}

std::string Hex(std::size_t value)
{
    std::ostringstream text;
    text << "0x" << std::hex << value;
    return text.str();
}

TextBankResult Failure(std::size_t offset, std::string message)
{
    TextBankResult result;
    result.ok = false;
    result.error.offset = offset;
    result.error.message = std::move(message);
    return result;
}

bool ReadFile(const std::filesystem::path& path,
              std::vector<std::uint8_t>& bytes, TextBankError& error)
{
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file) {
        error.offset = 0;
        error.message = "could not open '" + path.string() + "'";
        return false;
    }

    const std::streamoff end = file.tellg();
    if (end < 0) {
        error.offset = 0;
        error.message =
            "could not determine the size of '" + path.string() + "'";
        return false;
    }
    const auto unsignedSize = static_cast<std::uint64_t>(end);
    if (unsignedSize > std::numeric_limits<std::size_t>::max()) {
        error.offset = 0;
        error.message = "file '" + path.string() + "' is too large to load";
        return false;
    }

    bytes.resize(static_cast<std::size_t>(unsignedSize));
    file.seekg(0, std::ios::beg);
    if (!bytes.empty() &&
        !file.read(reinterpret_cast<char*>(bytes.data()),
                   static_cast<std::streamsize>(bytes.size()))) {
        error.offset = 0;
        error.message = "could not read '" + path.string() + "'";
        return false;
    }
    return true;
}

struct IndexRecord
{
    std::uint32_t id = 0;
    std::uint32_t offset = 0;
    std::size_t recordOffset = 0;
};

TextBankResult Parse(const std::vector<std::uint8_t>& index,
                     const std::vector<std::uint8_t>& data)
{
    if (index.empty()) {
        return Failure(0, "text index is empty");
    }
    if (index.size() % kRecordSize != 0) {
        return Failure(0, "truncated text index: " +
                              std::to_string(index.size()) +
                              " bytes is not a multiple of " +
                              std::to_string(kRecordSize));
    }
    if (data.empty()) {
        return Failure(0, "text data file is empty");
    }

    const std::size_t count = index.size() / kRecordSize;
    std::vector<IndexRecord> records;
    records.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        const std::size_t recordOffset = i * kRecordSize;
        IndexRecord record;
        record.recordOffset = recordOffset;
        record.id = ReadLe32(index, recordOffset);
        record.offset = ReadLe32(index, recordOffset + 4);

        if (record.offset >= data.size()) {
            return Failure(recordOffset + 4,
                           "text offset " + Hex(record.offset) +
                               " is at or past the end of the " +
                               std::to_string(data.size()) +
                               "-byte data file");
        }
        if (!records.empty() && record.offset <= records.back().offset) {
            return Failure(recordOffset + 4,
                           "text offsets are not strictly increasing (" +
                               Hex(record.offset) + " after " +
                               Hex(records.back().offset) + ")");
        }
        records.push_back(record);
    }

    TextBankResult result;
    result.indexSize = index.size();
    result.dataSize = data.size();
    result.entries.reserve(records.size());
    for (std::size_t i = 0; i < records.size(); ++i) {
        const IndexRecord& record = records[i];
        const std::size_t start = record.offset;
        const std::size_t end =
            i + 1 < records.size() ? records[i + 1].offset : data.size();
        if (end <= start) {
            return Failure(record.recordOffset + 4,
                           "text span is empty at offset " + Hex(start));
        }

        TextEntry entry;
        entry.id = record.id;
        entry.text.assign(reinterpret_cast<const char*>(data.data() + start),
                          end - start);
        result.entries.push_back(std::move(entry));
    }

    result.ok = true;
    return result;
}

} // namespace

std::string TextBankError::Format() const
{
    std::ostringstream text;
    text << "at 0x" << std::hex << offset << std::dec << ": " << message;
    return text.str();
}

TextLookup TextBankResult::GetText(std::uint32_t id) const
{
    for (const TextEntry& entry : entries) {
        if (entry.id == id)
            return {true, entry.text};
    }
    return {};
}

TextBankResult TextBank::Load(const std::filesystem::path& indexPath,
                              const std::filesystem::path& dataPath)
{
    try {
        std::vector<std::uint8_t> index;
        TextBankError error;
        if (!ReadFile(indexPath, index, error))
            return Failure(error.offset, std::move(error.message));

        std::vector<std::uint8_t> data;
        if (!ReadFile(dataPath, data, error))
            return Failure(error.offset, std::move(error.message));

        return Parse(index, data);
    } catch (const std::exception& error) {
        return Failure(0, std::string("unexpected error while loading: ") +
                              error.what());
    } catch (...) {
        return Failure(0, "unexpected non-standard error while loading");
    }
}

} // namespace sc2k::data
