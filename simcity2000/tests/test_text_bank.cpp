// TextBank loader tests. Synthetic index/data fixtures cover the error paths;
// golden checks use the caller-supplied Win95 TEXT_USA.IDX/TEXT_USA.DAT pair
// and skip cleanly when those copyrighted assets are absent.

#include "data/TextBank.h"

#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <string_view>
#include <vector>

#ifdef _WIN32
#include <process.h>
#else
#include <unistd.h>
#endif

namespace {

using Bytes = std::vector<std::uint8_t>;
namespace fs = std::filesystem;
using sc2k::data::TextBank;
using sc2k::data::TextBankResult;

long CurrentProcessId()
{
#ifdef _WIN32
    return static_cast<long>(_getpid());
#else
    return static_cast<long>(getpid());
#endif
}

#define CHECK(condition)                                                        \
    do {                                                                        \
        if (!(condition)) {                                                     \
            std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__,        \
                         #condition);                                           \
            return false;                                                       \
        }                                                                       \
    } while (0)

class TempFile
{
public:
    TempFile(const Bytes& bytes, const char* extension)
    {
        static unsigned counter = 0;
        path_ = fs::temp_directory_path() /
                ("sc2k_text_test_" + std::to_string(CurrentProcessId()) + "_" +
                 std::to_string(++counter) + extension);
        std::ofstream out(path_, std::ios::binary | std::ios::trunc);
        if (out) {
            out.write(reinterpret_cast<const char*>(bytes.data()),
                      static_cast<std::streamsize>(bytes.size()));
        }
        valid_ = static_cast<bool>(out);
    }

    ~TempFile()
    {
        std::error_code ec;
        fs::remove(path_, ec);
    }

    TempFile(const TempFile&) = delete;
    TempFile& operator=(const TempFile&) = delete;

    bool valid() const { return valid_; }
    const fs::path& path() const { return path_; }

private:
    fs::path path_;
    bool valid_ = false;
};

void AppendLe32(Bytes& out, std::uint32_t value)
{
    out.push_back(static_cast<std::uint8_t>(value & 0xFF));
    out.push_back(static_cast<std::uint8_t>((value >> 8) & 0xFF));
    out.push_back(static_cast<std::uint8_t>((value >> 16) & 0xFF));
    out.push_back(static_cast<std::uint8_t>((value >> 24) & 0xFF));
}

struct TextRecord
{
    std::uint32_t id = 0;
    std::string text;
};

struct TextFixture
{
    Bytes index;
    Bytes data;
};

TextFixture MakeTextFiles(const std::vector<TextRecord>& records)
{
    TextFixture fixture;
    std::uint32_t offset = 0;
    for (const TextRecord& record : records) {
        AppendLe32(fixture.index, record.id);
        AppendLe32(fixture.index, offset);
        fixture.data.insert(fixture.data.end(), record.text.begin(),
                            record.text.end());
        offset += static_cast<std::uint32_t>(record.text.size());
    }
    return fixture;
}

void SetIndexOffset(Bytes& index, std::size_t record, std::uint32_t offset)
{
    for (int i = 0; i < 4; ++i) {
        index[record * 8 + 4 + i] =
            static_cast<std::uint8_t>((offset >> (8 * i)) & 0xFF);
    }
}

bool TestLoadsByNumericId()
{
    const TextFixture fixture = MakeTextFiles({{7, "seven"}, {9, "nine"}});
    TempFile index(fixture.index, ".idx");
    TempFile data(fixture.data, ".dat");
    CHECK(index.valid());
    CHECK(data.valid());

    const TextBankResult result = TextBank::Load(index.path(), data.path());
    if (!result.ok)
        std::fprintf(stderr, "text bank load failed: %s\n",
                     result.error.Format().c_str());
    CHECK(result.ok);
    CHECK(result.indexSize == 16);
    CHECK(result.dataSize == 9);
    CHECK(result.entries.size() == 2);

    const auto seven = result.GetText(7);
    CHECK(seven.found);
    CHECK(seven.text == "seven");
    const auto nine = result.GetText(9);
    CHECK(nine.found);
    CHECK(nine.text == "nine");

    const auto missing = result.GetText(8);
    CHECK(!missing.found);
    CHECK(missing.text.empty());
    return true;
}

bool TestSpansUseNextOffsetAndPreserveEmbeddedNul()
{
    const std::string binaryText("a\0b", 3);
    const TextFixture fixture = MakeTextFiles({{1, binaryText}, {2, "tail"}});
    TempFile index(fixture.index, ".idx");
    TempFile data(fixture.data, ".dat");
    CHECK(index.valid());
    CHECK(data.valid());

    const TextBankResult result = TextBank::Load(index.path(), data.path());
    CHECK(result.ok);
    const auto first = result.GetText(1);
    CHECK(first.found);
    CHECK(first.text.size() == 3);
    CHECK(first.text[0] == 'a');
    CHECK(first.text[1] == '\0');
    CHECK(first.text[2] == 'b');

    const auto last = result.GetText(2);
    CHECK(last.found);
    CHECK(last.text == "tail");
    return true;
}

bool TestDuplicateIdResolvesFirst()
{
    // The original 0x004248BA scanner breaks on the first matching record.
    const TextFixture fixture =
        MakeTextFiles({{5, "first"}, {5, "second"}});
    TempFile index(fixture.index, ".idx");
    TempFile data(fixture.data, ".dat");
    CHECK(index.valid());
    CHECK(data.valid());

    const TextBankResult result = TextBank::Load(index.path(), data.path());
    CHECK(result.ok);
    const auto hit = result.GetText(5);
    CHECK(hit.found);
    CHECK(hit.text == "first");
    return true;
}

bool TestMissingIndexFile()
{
    const TextFixture fixture = MakeTextFiles({{1, "one"}});
    TempFile data(fixture.data, ".dat");
    CHECK(data.valid());
    const fs::path missing =
        fs::temp_directory_path() / "sc2k_text_test_missing.idx";
    std::error_code ec;
    fs::remove(missing, ec);

    const TextBankResult result = TextBank::Load(missing, data.path());
    CHECK(!result.ok);
    CHECK(result.entries.empty());
    CHECK(result.error.message.find("open") != std::string::npos);
    return true;
}

bool TestMissingDataFile()
{
    const TextFixture fixture = MakeTextFiles({{1, "one"}});
    TempFile index(fixture.index, ".idx");
    CHECK(index.valid());
    const fs::path missing =
        fs::temp_directory_path() / "sc2k_text_test_missing.dat";
    std::error_code ec;
    fs::remove(missing, ec);

    const TextBankResult result = TextBank::Load(index.path(), missing);
    CHECK(!result.ok);
    CHECK(result.entries.empty());
    CHECK(result.error.message.find("open") != std::string::npos);
    return true;
}

bool TestTruncatedIndex()
{
    TextFixture fixture = MakeTextFiles({{1, "one"}});
    fixture.index.pop_back();
    TempFile index(fixture.index, ".idx");
    TempFile data(fixture.data, ".dat");
    CHECK(index.valid());
    CHECK(data.valid());

    const TextBankResult result = TextBank::Load(index.path(), data.path());
    CHECK(!result.ok);
    CHECK(result.entries.empty());
    CHECK(result.error.message.find("index") != std::string::npos);
    return true;
}

bool TestEmptyIndex()
{
    TempFile index(Bytes{}, ".idx");
    TempFile data(Bytes{'x'}, ".dat");
    CHECK(index.valid());
    CHECK(data.valid());

    const TextBankResult result = TextBank::Load(index.path(), data.path());
    CHECK(!result.ok);
    CHECK(result.entries.empty());
    CHECK(result.error.message.find("empty") != std::string::npos);
    return true;
}

bool TestEmptyDataFile()
{
    const TextFixture fixture = MakeTextFiles({{1, "one"}});
    TempFile index(fixture.index, ".idx");
    TempFile data(Bytes{}, ".dat");
    CHECK(index.valid());
    CHECK(data.valid());

    const TextBankResult result = TextBank::Load(index.path(), data.path());
    CHECK(!result.ok);
    CHECK(result.entries.empty());
    CHECK(result.error.message.find("empty") != std::string::npos);
    return true;
}

bool TestTruncatedDataFile()
{
    // Cut the data file at the last record's start so its offset is past EOF.
    const TextFixture fixture =
        MakeTextFiles({{1, "one"}, {2, "two"}, {3, "three"}});
    Bytes truncated = fixture.data;
    truncated.resize(6);
    TempFile index(fixture.index, ".idx");
    TempFile data(truncated, ".dat");
    CHECK(index.valid());
    CHECK(data.valid());

    const TextBankResult result = TextBank::Load(index.path(), data.path());
    CHECK(!result.ok);
    CHECK(result.entries.empty());
    CHECK(result.error.message.find("past") != std::string::npos);
    return true;
}

bool TestOffsetPastEnd()
{
    TextFixture fixture = MakeTextFiles({{1, "one"}, {2, "two"}});
    SetIndexOffset(fixture.index, 1,
                   static_cast<std::uint32_t>(fixture.data.size() + 1));
    TempFile index(fixture.index, ".idx");
    TempFile data(fixture.data, ".dat");
    CHECK(index.valid());
    CHECK(data.valid());

    const TextBankResult result = TextBank::Load(index.path(), data.path());
    CHECK(!result.ok);
    CHECK(result.entries.empty());
    CHECK(result.error.message.find("past") != std::string::npos);
    return true;
}

bool TestNonMonotonicOffsets()
{
    TextFixture fixture = MakeTextFiles({{1, "one"}, {2, "two"}});
    // Point the second record back at the first record's text.
    SetIndexOffset(fixture.index, 1, 0);
    TempFile index(fixture.index, ".idx");
    TempFile data(fixture.data, ".dat");
    CHECK(index.valid());
    CHECK(data.valid());

    const TextBankResult result = TextBank::Load(index.path(), data.path());
    CHECK(!result.ok);
    CHECK(result.entries.empty());
    CHECK(result.error.message.find("increasing") != std::string::npos);
    return true;
}

bool TestEqualOffsetsRejected()
{
    TextFixture fixture = MakeTextFiles({{1, "one"}, {2, "two"}});
    // Give the second record the same offset as the first.
    const std::uint32_t firstOffset =
        static_cast<std::uint32_t>(fixture.index[4]) |
        (static_cast<std::uint32_t>(fixture.index[5]) << 8) |
        (static_cast<std::uint32_t>(fixture.index[6]) << 16) |
        (static_cast<std::uint32_t>(fixture.index[7]) << 24);
    SetIndexOffset(fixture.index, 1, firstOffset);
    TempFile index(fixture.index, ".idx");
    TempFile data(fixture.data, ".dat");
    CHECK(index.valid());
    CHECK(data.valid());

    const TextBankResult result = TextBank::Load(index.path(), data.path());
    CHECK(!result.ok);
    CHECK(result.entries.empty());
    CHECK(result.error.message.find("increasing") != std::string::npos);
    return true;
}

fs::path DemoPath(const char* name)
{
#ifdef SC2K_DEMO_DIR
    return fs::path(SC2K_DEMO_DIR) / name;
#else
    (void)name;
    return {};
#endif
}

bool TestGoldenDemoText()
{
    const fs::path index = DemoPath("TEXT_USA.IDX");
    const fs::path data = DemoPath("TEXT_USA.DAT");
    std::error_code ec;
    if (index.empty() || data.empty() || !fs::exists(index, ec) ||
        !fs::exists(data, ec)) {
        std::printf("SKIP: TEXT_USA.IDX/TEXT_USA.DAT not found\n");
        return true;
    }

    const TextBankResult result = TextBank::Load(index, data);
    if (!result.ok) {
        std::fprintf(stderr, "TEXT_USA load failed: %s\n",
                     result.error.Format().c_str());
        return false;
    }

    CHECK(result.indexSize == 1352);
    CHECK(result.dataSize == 42974);
    CHECK(result.entries.size() == 169);

    const auto id500 = result.GetText(500);
    CHECK(id500.found);
    CHECK(id500.text ==
          "Hold down the shift key while clicking the mouse on any button or "
          "area.  This will bring up this help dialog with a detailed "
          "description of the tool or display.");

    const auto id1000 = result.GetText(1000);
    CHECK(id1000.found);
    CHECK(id1000.text ==
          "COAL POWER - coal plants generate large amounts of vile black "
          "smoke that will cover your buildings in soot.  Your citizens may "
          "start complaining when they have to repaint their buildings every "
          "two years.");

    const auto id1001 = result.GetText(1001);
    CHECK(id1001.found);
    CHECK(id1001.text ==
          "HYDRO ELECTRIC - water generators are very clean and efficient, "
          "but require a large investment of capital.  They require only "
          "minimal maintenance.\r\n");

    const auto id1002 = result.GetText(1002);
    CHECK(id1002.found);
    CHECK(id1002.text ==
          "OIL POWER - the use of oil power fluctuates with the cost of "
          "petroleum.  It is marginally cleaner than coal power.\r\n");

    // ID 128 is out of numeric order in the index, so lookup must scan rather
    // than binary-search a sorted table.
    const auto id128 = result.GetText(128);
    CHECK(id128.found);
    CHECK(id128.text.find("This is a demonstration copy\r\n") !=
          std::string::npos);

    CHECK(!result.GetText(4444).found);
    CHECK(!result.GetText(9999).found);
    return true;
}

} // namespace

int RunTextBankTests()
{
    struct TestCase
    {
        const char* name;
        bool (*run)();
    };
    const TestCase tests[] = {
        {"loads by numeric ID", TestLoadsByNumericId},
        {"spans use next offset; NUL preserved",
         TestSpansUseNextOffsetAndPreserveEmbeddedNul},
        {"duplicate ID resolves first", TestDuplicateIdResolvesFirst},
        {"missing index file", TestMissingIndexFile},
        {"missing data file", TestMissingDataFile},
        {"truncated index", TestTruncatedIndex},
        {"empty index", TestEmptyIndex},
        {"empty data file", TestEmptyDataFile},
        {"truncated data file", TestTruncatedDataFile},
        {"offset past end", TestOffsetPastEnd},
        {"non-monotonic offsets", TestNonMonotonicOffsets},
        {"equal offsets rejected", TestEqualOffsetsRejected},
        {"golden TEXT_USA", TestGoldenDemoText},
    };

    int failures = 0;
    for (const TestCase& test : tests) {
        if (!test.run()) {
            std::fprintf(stderr, "textbank: FAILED %s\n", test.name);
            ++failures;
        }
    }
    std::printf("textbank: %zu tests, %d failed\n", std::size(tests),
                failures);
    return failures == 0 ? 0 : 1;
}
