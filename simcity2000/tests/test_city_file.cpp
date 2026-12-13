// CityFile loader tests: minimal synthetic containers for error paths plus
// golden checks against the caller-supplied demo cities. Golden tests skip
// cleanly when the original data is absent so the repository stays free of
// copyrighted assets.

#include "data/CityFile.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include <vector>

#ifdef _WIN32
#include <process.h>
#else
#include <unistd.h>
#endif

namespace {

using Bytes = std::vector<std::uint8_t>;
namespace fs = std::filesystem;
using sc2k::data::CityFile;
using sc2k::data::CityFileResult;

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
    explicit TempFile(const Bytes& bytes)
    {
        static unsigned counter = 0;
        path_ = fs::temp_directory_path() /
                ("sc2k_city_test_" + std::to_string(CurrentProcessId()) + "_" +
                 std::to_string(++counter) + ".sc2");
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

void AppendBe32(Bytes& out, std::uint32_t value)
{
    out.push_back(static_cast<std::uint8_t>((value >> 24) & 0xFF));
    out.push_back(static_cast<std::uint8_t>((value >> 16) & 0xFF));
    out.push_back(static_cast<std::uint8_t>((value >> 8) & 0xFF));
    out.push_back(static_cast<std::uint8_t>(value & 0xFF));
}

void AppendText(Bytes& out, const char* text, std::size_t size)
{
    out.insert(out.end(), text, text + size);
}

// Chunks in these files chain directly, with no IFF pad byte even when the
// stored size is odd (confirmed against both demo cities).
void AppendChunk(Bytes& out, const char* id, const Bytes& payload)
{
    AppendText(out, id, 4);
    AppendBe32(out, static_cast<std::uint32_t>(payload.size()));
    out.insert(out.end(), payload.begin(), payload.end());
}

// Literal-free RLE: runs of a single zero byte, up to the documented maximum
// repeat count. Used to build compact synthetic city chunks.
Bytes ZeroRunRle(std::size_t count)
{
    Bytes out;
    while (count > 0) {
        const std::size_t run = count < 127 ? count : 127;
        if (run == 1) {
            // Control byte 128 is not a valid repeat code, so encode a single
            // trailing zero as a one-byte literal run instead.
            out.push_back(0x01);
            out.push_back(0);
        } else {
            out.push_back(static_cast<std::uint8_t>(run + 127));
            out.push_back(0);
        }
        count -= run;
    }
    return out;
}

// Literal-only zero runs; 4,800 zeros encode to an odd number of stored bytes,
// which lets the container test exercise optional IFF padding.
Bytes LiteralZeroRle(std::size_t count)
{
    Bytes out;
    while (count > 0) {
        const std::size_t run = count < 126 ? count : 126;
        out.push_back(static_cast<std::uint8_t>(run));
        out.insert(out.end(), run, 0);
        count -= run;
    }
    return out;
}

Bytes WrapForm(const Bytes& chunks)
{
    Bytes file;
    AppendText(file, "FORM", 4);
    AppendBe32(file, static_cast<std::uint32_t>(4 + chunks.size()));
    AppendText(file, "SCDH", 4);
    file.insert(file.end(), chunks.begin(), chunks.end());
    return file;
}

void AppendStandardChunks(Bytes& chunks)
{
    AppendChunk(chunks, "ALTM", Bytes(sc2k::sim::kAltmSize, 0));
    AppendChunk(chunks, "XTER", ZeroRunRle(sc2k::sim::kTileCount));
    AppendChunk(chunks, "XBLD", ZeroRunRle(sc2k::sim::kTileCount));
    AppendChunk(chunks, "XZON", ZeroRunRle(sc2k::sim::kTileCount));
    AppendChunk(chunks, "XBIT", ZeroRunRle(sc2k::sim::kTileCount));
}

Bytes MakeCityWithMiscPayload(const Bytes& miscPayload, bool withCnam = false)
{
    Bytes chunks;
    if (withCnam) {
        Bytes cnam(sc2k::sim::kCnamSize, 0);
        cnam[0] = 0x1F;
        const char name[] = "TESTCITY";
        for (std::size_t i = 0; i < sizeof(name) - 1; ++i)
            cnam[i + 1] = static_cast<std::uint8_t>(name[i]);
        AppendChunk(chunks, "CNAM", cnam);
    }
    AppendChunk(chunks, "MISC", miscPayload);
    AppendStandardChunks(chunks);
    return WrapForm(chunks);
}

Bytes MakeMinimalCity(bool withCnam = false)
{
    return MakeCityWithMiscPayload(ZeroRunRle(sc2k::sim::kMiscSize), withCnam);
}

struct RetainedLayer
{
    const char* id;
    std::size_t size;
    bool raw;
    const std::uint8_t* (*data)(const sc2k::sim::CityModel&);
};

#define LAYER(id, member, size, raw) \
    {id, sc2k::sim::size, raw, [](const sc2k::sim::CityModel& city) { \
        return city.member ? city.member->data() : nullptr; }}
const RetainedLayer kRetainedLayers[] = {
    LAYER("CNAM", cnam, kCnamSize, true),
    LAYER("XUND", xund, kTileCount, false),
    LAYER("XTXT", xtxt, kTileCount, false),
    LAYER("XLAB", xlab, kXlabSize, false),
    LAYER("XMIC", xmic, kXmicSize, false),
    LAYER("XTHG", xthg, kXthgSize, false),
    LAYER("XTRF", xtrf, kXtrfSize, false),
    LAYER("XPLT", xplt, kXpltSize, false),
    LAYER("XVAL", xval, kXvalSize, false),
    LAYER("XCRM", xcrm, kXcrmSize, false),
    LAYER("XPLC", xplc, kXplcSize, false),
    LAYER("XFIR", xfir, kXfirSize, false),
    LAYER("XPOP", xpop, kXpopSize, false),
    LAYER("XROG", xrog, kXrogSize, false),
    LAYER("XGRP", xgrp, kXgrpSize, false),
};
#undef LAYER

Bytes LayerPattern(std::size_t size, unsigned seed)
{
    Bytes bytes(size);
    for (std::size_t i = 0; i < size; ++i)
        bytes[i] = static_cast<std::uint8_t>(i * 37 + seed);
    return bytes;
}

Bytes LiteralRle(const Bytes& bytes)
{
    Bytes encoded;
    for (std::size_t start = 0; start < bytes.size(); start += 127) {
        const auto size = std::min<std::size_t>(127, bytes.size() - start);
        encoded.push_back(static_cast<std::uint8_t>(size));
        encoded.insert(encoded.end(), bytes.begin() + start, bytes.begin() + start + size);
    }
    return encoded;
}

bool TestRetainedLayersAndPresence()
{
    // Missing, present-zero and distinct patterned payloads are different inputs.
    for (unsigned mode = 0; mode < 3; ++mode) {
        Bytes chunks;
        AppendChunk(chunks, "MISC", ZeroRunRle(sc2k::sim::kMiscSize));
        AppendStandardChunks(chunks);
        if (mode) {
            unsigned seed = 17;
            for (const auto& layer : kRetainedLayers) {
                const Bytes payload = mode == 1 ? Bytes(layer.size, 0) : LayerPattern(layer.size, seed);
                AppendChunk(chunks, layer.id, layer.raw ? payload : LiteralRle(payload));
                seed += 11;
            }
        }
        TempFile file(WrapForm(chunks));
        CHECK(file.valid());
        const auto result = CityFile::Load(file.path());
        CHECK(result.ok);
        unsigned seed = 17;
        for (const auto& layer : kRetainedLayers) {
            const auto* data = layer.data(result.city);
            if (!mode) {
                CHECK(data == nullptr);
            } else {
                CHECK(data != nullptr);
                const Bytes expected = mode == 1 ? Bytes(layer.size, 0) : LayerPattern(layer.size, seed);
                if (!std::equal(expected.begin(), expected.end(), data)) {
                    std::fprintf(stderr, "retained payload differs: %s\n", layer.id);
                    return false;
                }
            }
            seed += 11;
        }
    }
    return true;
}

bool TestLateLayerFailureIsTransactional()
{
    Bytes chunks;
    AppendChunk(chunks, "MISC", ZeroRunRle(sc2k::sim::kMiscSize));
    AppendStandardChunks(chunks);
    for (const auto& layer : kRetainedLayers) {
        const Bytes payload = LayerPattern(layer.size, 51);
        AppendChunk(chunks, layer.id, std::string(layer.id) == "XGRP" ? Bytes{0} :
                    layer.raw ? payload : LiteralRle(payload));
    }
    TempFile file(WrapForm(chunks));
    CHECK(file.valid());
    const auto result = CityFile::Load(file.path());
    CHECK(!result.ok);
    CHECK(result.error.chunkId == "XGRP");
    for (const auto& layer : kRetainedLayers)
        CHECK(layer.data(result.city) == nullptr);
    CHECK(result.city.name.empty());
    return true;
}

// Keep large result temporaries outside the comparison frame's Win32 stack.
std::unique_ptr<CityFileResult> OwnedPath(const fs::path& path){return std::make_unique<CityFileResult>(CityFile::Load(path));}
std::unique_ptr<CityFileResult> OwnedBytes(const Bytes& bytes){return std::make_unique<CityFileResult>(CityFile::LoadBytes(bytes));}
bool TestOwnedBufferEntry()
{
    Bytes chunks;AppendChunk(chunks,"MISC",ZeroRunRle(sc2k::sim::kMiscSize));AppendStandardChunks(chunks);
    for(const auto& layer:kRetainedLayers){const auto payload=LayerPattern(layer.size,17);AppendChunk(chunks,layer.id,layer.raw?payload:LiteralRle(payload));}
    Bytes bytes=WrapForm(chunks);TempFile file(bytes);CHECK(file.valid());
    const auto path=OwnedPath(file.path());const auto buffer=OwnedBytes(bytes);
    CHECK(path->ok&&buffer->ok&&path->city.name==buffer->city.name&&path->city.chunkCount==buffer->city.chunkCount);
    CHECK(path->city.misc==buffer->city.misc&&path->city.altm==buffer->city.altm&&path->city.xter==buffer->city.xter&&path->city.xbld==buffer->city.xbld&&path->city.xzon==buffer->city.xzon&&path->city.xbit==buffer->city.xbit);
    for(const auto& layer:kRetainedLayers){CHECK(layer.data(path->city)&&layer.data(buffer->city));CHECK(std::equal(layer.data(path->city),layer.data(path->city)+layer.size,layer.data(buffer->city)));}
    bytes.clear();bytes.shrink_to_fit();CHECK((*buffer->city.xund)[0]==17&&(*buffer->city.xund)[1]==54);
    std::vector<Bytes> bad{{},Bytes{'F','O','R','M'},MakeMinimalCity()};bad.back()[4]=0xff;
    Bytes late;AppendChunk(late,"MISC",ZeroRunRle(sc2k::sim::kMiscSize));AppendStandardChunks(late);AppendChunk(late,"XUND",ZeroRunRle(sc2k::sim::kTileCount));AppendChunk(late,"XTHG",ZeroRunRle(sc2k::sim::kXthgSize-1));bad.push_back(WrapForm(late));
    for(const auto& input:bad){TempFile invalid(input);CHECK(invalid.valid());const auto a=OwnedPath(invalid.path());const auto b=OwnedBytes(input);
        CHECK(!a->ok&&!b->ok&&a->error.chunkId==b->error.chunkId&&a->error.offset==b->error.offset&&a->error.message==b->error.message);
        CHECK(!b->city.xund&&b->city.chunkCount==0&&b->city.name.empty());}
    return true;
}

bool TestScenarioMetadata()
{
    Bytes chunks;
    AppendChunk(chunks,"MISC",ZeroRunRle(sc2k::sim::kMiscSize));
    AppendStandardChunks(chunks);
    Bytes conditions(56,0);
    conditions[0]=128;
    conditions[9]=12;
    AppendChunk(chunks,"SCEN",conditions);
    AppendChunk(chunks,"TEXT",{128,0,0,0,'T'});
    AppendChunk(chunks,"TEXT",{129,0,0,0,'A'});
    AppendChunk(chunks,"TMPL",{0});
    AppendChunk(chunks,"OTHR",{1});
    auto valid=chunks;
    AppendChunk(valid,"PICT",{128,0,0,0,0,2,0,2,18,19,255,20,21,0});
    auto result=std::make_unique<CityFileResult>(CityFile::LoadBytes(WrapForm(valid)));
    CHECK(*result && result->scenario.Playable());
    auto& s=result->scenario;
    CHECK(s.Months()==12 && s.summary=="T" && s.description=="A");
    CHECK(s.metadataChunks==5 && result->city.chunkCount-s.metadataChunks==7);
    CHECK(s.width==2 && s.height==2 && s.picture==Bytes({18,19,20,21}));
    s.conditions[9]=0;
    CHECK(!s.Playable());
    s.conditions[9]=1;
    s.conditions[5]=1;
    s.conditions[6]=128;
    CHECK(!s.Playable());
    AppendChunk(chunks,"PICT",{128,0,0,0,255,255,255,255});
    auto broken=CityFile::LoadBytes(WrapForm(chunks));
    CHECK(broken && broken.scenario.Playable() && broken.scenario.picture.empty());
    return true;
}

bool TestMinimalContainerWithoutCnam()
{
    const Bytes bytes = MakeMinimalCity(false);
    TempFile file(bytes);
    CHECK(file.valid());

    const CityFileResult result = CityFile::Load(file.path());
    if (!result.ok)
        std::fprintf(stderr, "minimal city load failed: %s\n",
                     result.error.Format().c_str());
    CHECK(result.ok);
    CHECK(result.city.chunkCount == 6);
    CHECK(result.city.name.empty());
    CHECK(result.city.altm[0] == 0);
    CHECK(result.city.xter[0] == 0);
    CHECK(result.city.xbld[0] == 0);
    CHECK(result.city.xzon[0] == 0);
    CHECK(result.city.xbit[0] == 0);
    CHECK(result.city.misc[0] == 0);
    return true;
}

bool TestMinimalContainerWithCnam()
{
    const Bytes bytes = MakeMinimalCity(true);
    TempFile file(bytes);
    CHECK(file.valid());

    const CityFileResult result = CityFile::Load(file.path());
    if (!result.ok)
        std::fprintf(stderr, "CNAM city load failed: %s\n",
                     result.error.Format().c_str());
    CHECK(result.ok);
    CHECK(result.city.chunkCount == 7);
    CHECK(result.city.name == "TESTCITY");
    return true;
}

bool TestOptionalPadAfterOddChunk()
{
    const Bytes miscPayload = LiteralZeroRle(sc2k::sim::kMiscSize);
    CHECK(miscPayload.size() % 2 == 1);

    Bytes chunks;
    AppendChunk(chunks, "MISC", miscPayload);
    chunks.push_back(0); // strict IFF pad byte after the odd-sized chunk
    AppendStandardChunks(chunks);

    TempFile file(WrapForm(chunks));
    CHECK(file.valid());

    const CityFileResult result = CityFile::Load(file.path());
    if (!result.ok)
        std::fprintf(stderr, "padded city load failed: %s\n",
                     result.error.Format().c_str());
    CHECK(result.ok);
    CHECK(result.city.chunkCount == 6);
    CHECK(result.city.misc[0] == 0);
    return true;
}

bool TestOddChunkWithoutPad()
{
    const Bytes miscPayload = LiteralZeroRle(sc2k::sim::kMiscSize);
    CHECK(miscPayload.size() % 2 == 1);

    Bytes chunks;
    AppendChunk(chunks, "MISC", miscPayload);
    AppendStandardChunks(chunks); // next chunk follows immediately, no pad

    TempFile file(WrapForm(chunks));
    CHECK(file.valid());

    const CityFileResult result = CityFile::Load(file.path());
    if (!result.ok)
        std::fprintf(stderr, "unpadded odd city load failed: %s\n",
                     result.error.Format().c_str());
    CHECK(result.ok);
    CHECK(result.city.chunkCount == 6);
    return true;
}

bool TestPadBeforeUnknownChunk()
{
    const Bytes miscPayload = LiteralZeroRle(sc2k::sim::kMiscSize);
    CHECK(miscPayload.size() % 2 == 1);

    Bytes chunks;
    AppendChunk(chunks, "MISC", miscPayload);
    chunks.push_back(0); // pad before an unknown (but printable) chunk ID
    AppendChunk(chunks, "ZZZZ", Bytes{4, 3, 2, 1});
    AppendStandardChunks(chunks);

    TempFile file(WrapForm(chunks));
    CHECK(file.valid());

    const CityFileResult result = CityFile::Load(file.path());
    if (!result.ok)
        std::fprintf(stderr, "pad-before-unknown city load failed: %s\n",
                     result.error.Format().c_str());
    CHECK(result.ok);
    CHECK(result.city.chunkCount == 7);
    CHECK(result.city.misc[0] == 0);
    return true;
}

bool TestTrailingPadAfterOddChunk()
{
    Bytes chunks;
    AppendStandardChunks(chunks);
    AppendChunk(chunks, "MISC", LiteralZeroRle(sc2k::sim::kMiscSize));
    chunks.push_back(0); // trailing IFF pad after the odd-size final chunk

    TempFile file(WrapForm(chunks));
    CHECK(file.valid());

    const CityFileResult result = CityFile::Load(file.path());
    if (!result.ok)
        std::fprintf(stderr, "trailing-pad city load failed: %s\n",
                     result.error.Format().c_str());
    CHECK(result.ok);
    CHECK(result.city.chunkCount == 6);
    return true;
}

bool TestMalformedPad()
{
    const Bytes miscPayload = LiteralZeroRle(sc2k::sim::kMiscSize);
    CHECK(miscPayload.size() % 2 == 1);

    Bytes chunks;
    AppendChunk(chunks, "MISC", miscPayload);
    const std::size_t padOffset = 12 + 8 + miscPayload.size();
    chunks.push_back(0);
    chunks.push_back(1);
    chunks.push_back(2);
    chunks.push_back(3);

    TempFile file(WrapForm(chunks));
    CHECK(file.valid());

    const CityFileResult result = CityFile::Load(file.path());
    CHECK(!result.ok);
    CHECK(result.error.chunkId == "MISC");
    CHECK(result.error.offset == padOffset);
    CHECK(result.error.message.find("pad") != std::string::npos);
    return true;
}

bool TestRleLiteralAndRepeat()
{
    Bytes payload;
    payload.push_back(0x02); // two literal bytes
    payload.push_back(0x11);
    payload.push_back(0x22);
    payload.push_back(0x83); // repeat the next byte 4 times (131 - 127)
    payload.push_back(0x33);
    const Bytes rest = ZeroRunRle(sc2k::sim::kMiscSize - 6);
    payload.insert(payload.end(), rest.begin(), rest.end());

    TempFile file(MakeCityWithMiscPayload(payload));
    CHECK(file.valid());

    const CityFileResult result = CityFile::Load(file.path());
    if (!result.ok)
        std::fprintf(stderr, "RLE city load failed: %s\n",
                     result.error.Format().c_str());
    CHECK(result.ok);
    CHECK(result.city.misc[0] == 0x11);
    CHECK(result.city.misc[1] == 0x22);
    CHECK(result.city.misc[2] == 0x33);
    CHECK(result.city.misc[3] == 0x33);
    CHECK(result.city.misc[4] == 0x33);
    CHECK(result.city.misc[5] == 0x33);
    CHECK(result.city.misc[6] == 0x00);
    return true;
}

bool TestInvalidRleZero()
{
    TempFile file(MakeCityWithMiscPayload(Bytes{0x00}));
    CHECK(file.valid());

    const CityFileResult result = CityFile::Load(file.path());
    CHECK(!result.ok);
    CHECK(result.error.chunkId == "MISC");
    CHECK(result.error.offset == 0x0c);
    CHECK(result.error.message.find("RLE") != std::string::npos);
    return true;
}

bool TestInvalidRle128()
{
    TempFile file(MakeCityWithMiscPayload(Bytes{0x80}));
    CHECK(file.valid());

    const CityFileResult result = CityFile::Load(file.path());
    CHECK(!result.ok);
    CHECK(result.error.chunkId == "MISC");
    CHECK(result.error.offset == 0x0c);
    CHECK(result.error.message.find("128") != std::string::npos);
    return true;
}

bool TestTruncatedRleLiteral()
{
    TempFile file(MakeCityWithMiscPayload(Bytes{0x05, 0x01, 0x02}));
    CHECK(file.valid());

    const CityFileResult result = CityFile::Load(file.path());
    CHECK(!result.ok);
    CHECK(result.error.chunkId == "MISC");
    CHECK(result.error.message.find("literal") != std::string::npos);
    return true;
}

bool TestTruncatedRleRepeat()
{
    TempFile file(MakeCityWithMiscPayload(Bytes{0xFF}));
    CHECK(file.valid());

    const CityFileResult result = CityFile::Load(file.path());
    CHECK(!result.ok);
    CHECK(result.error.chunkId == "MISC");
    CHECK(result.error.message.find("repeat") != std::string::npos);
    return true;
}

bool TestMismatchedUncompressedSize()
{
    TempFile file(MakeCityWithMiscPayload(ZeroRunRle(sc2k::sim::kMiscSize - 1)));
    CHECK(file.valid());

    const CityFileResult result = CityFile::Load(file.path());
    CHECK(!result.ok);
    CHECK(result.error.chunkId == "MISC");
    CHECK(result.error.message.find("4800") != std::string::npos);
    return true;
}

bool TestMalformedFormSize()
{
    Bytes bytes = MakeMinimalCity(false);
    bytes[7] = static_cast<std::uint8_t>(bytes[7] + 1);
    TempFile file(bytes);
    CHECK(file.valid());

    const CityFileResult result = CityFile::Load(file.path());
    CHECK(!result.ok);
    CHECK(result.error.offset == 4);
    CHECK(result.error.message.find("FORM") != std::string::npos);
    return true;
}

bool TestWrongFormType()
{
    Bytes bytes = MakeMinimalCity(false);
    bytes[8] = 'X';
    TempFile file(bytes);
    CHECK(file.valid());

    const CityFileResult result = CityFile::Load(file.path());
    CHECK(!result.ok);
    CHECK(result.error.offset == 8);
    CHECK(result.error.message.find("SCDH") != std::string::npos);
    return true;
}

bool TestTooShort()
{
    TempFile file(Bytes{'F', 'O', 'R', 'M'});
    CHECK(file.valid());

    const CityFileResult result = CityFile::Load(file.path());
    CHECK(!result.ok);
    CHECK(result.error.message.find("FORM") != std::string::npos);
    return true;
}

bool TestTruncatedChunkHeader()
{
    const Bytes chunks{'M', 'I', 'S', 'C'};
    TempFile file(WrapForm(chunks));
    CHECK(file.valid());

    const CityFileResult result = CityFile::Load(file.path());
    CHECK(!result.ok);
    CHECK(result.error.offset == 0x0c);
    CHECK(result.error.message.find("chunk header") != std::string::npos);
    return true;
}

bool TestTruncatedChunkPayload()
{
    Bytes chunks;
    AppendText(chunks, "MISC", 4);
    AppendBe32(chunks, 100);
    chunks.push_back(1);
    chunks.push_back(2);
    chunks.push_back(3);
    TempFile file(WrapForm(chunks));
    CHECK(file.valid());

    const CityFileResult result = CityFile::Load(file.path());
    CHECK(!result.ok);
    CHECK(result.error.chunkId == "MISC");
    CHECK(result.error.offset == 0x0c);
    CHECK(result.error.message.find("truncated") != std::string::npos);
    return true;
}

bool TestFormatSanitizesChunkId()
{
    sc2k::data::CityFileError error;
    error.chunkId = std::string("M\0IS", 4);
    error.offset = 0x0c;
    error.message = "truncated chunk header";

    const std::string text = error.Format();
    CHECK(text.find('\0') == std::string::npos);
    CHECK(text.find("M?IS") != std::string::npos);
    CHECK(text.find("0xc") != std::string::npos);
    CHECK(text == "chunk 'M?IS' at 0xc: truncated chunk header");
    return true;
}

bool TestMissingFile()
{
    const fs::path missing =
        fs::temp_directory_path() / "sc2k_city_test_missing_file.sc2";
    std::error_code ec;
    fs::remove(missing, ec);

    const CityFileResult result = CityFile::Load(missing);
    CHECK(!result.ok);
    CHECK(result.error.message.find("open") != std::string::npos);
    return true;
}

bool GoldenTiles(const sc2k::sim::CityModel& city)
{
    // Values derived from the Win95/Mac demo city, not guessed.
    CHECK(city.altm[0] == 4);
    CHECK(city.altm[1] == 4);
    CHECK(city.altm[7738] == 3206);
    CHECK(city.xter[28] == 38);
    CHECK(city.xbld[15] == 6);
    CHECK(city.xbit[28] == 4);
    CHECK(city.misc[0] == 0);
    CHECK(city.misc[1] == 0);
    CHECK(city.misc[2] == 1);
    CHECK(city.misc[3] == 0x22);
    return true;
}

bool GoldenRetainedLayers(const sc2k::sim::CityModel& city)
{
    // FNV-1a32 of complete decoded payloads, independently calculated from the
    // supplied Win95 city (SHA-256 9c4c6e36...fe42da4), not from this loader.
    const std::uint32_t expected[] = {
        0xe6e84c96u, 0x427ae127u, 0x3f203338u, 0xcbb1fbb6u, 0xc3a25340u,
        0x24accf97u, 0x4c078e11u, 0x1b4b0ce5u, 0x2862bac8u, 0x15be1faau,
        0xc5de2ee0u, 0xb7e6e909u, 0xcf270729u, 0xf0067aadu, 0x70ae79b9u,
    };
    static_assert(std::size(expected) == std::size(kRetainedLayers));
    for (std::size_t index = 0; index < std::size(kRetainedLayers); ++index) {
        const auto& layer = kRetainedLayers[index];
        const auto* data = layer.data(city);
        CHECK(data != nullptr);
        std::uint32_t checksum = 2166136261u;
        for (std::size_t i = 0; i < layer.size; ++i)
            checksum = (checksum ^ data[i]) * 16777619u;
        if (checksum != expected[index]) {
            std::fprintf(stderr, "golden retained layer differs: %s\n", layer.id);
            return false;
        }
    }
    return true;
}

bool CheckCityRoundTrip(const sc2k::sim::CityModel& city)
{
    const auto encoded = CityFile::EncodeCity(city);
    const TempFile saved(encoded);
    CHECK(saved.valid());
    auto loaded = CityFile::Load(saved.path());
    CHECK(loaded);
    CHECK(loaded.city.misc == city.misc);
    CHECK(loaded.city.altm == city.altm);
    CHECK(loaded.city.xter == city.xter);
    CHECK(loaded.city.xbld == city.xbld);
    CHECK(loaded.city.xzon == city.xzon);
    CHECK(loaded.city.xbit == city.xbit);
    std::size_t chunks = 6;
    for (const auto& layer : kRetainedLayers) {
        const auto* before = layer.data(city);
        const auto* after = layer.data(loaded.city);
        CHECK(bool(before) == bool(after));
        if (before) {
            ++chunks;
            CHECK(std::equal(before, before + layer.size, after));
        }
    }
    CHECK(loaded.city.chunkCount == chunks);
    CHECK(CityFile::EncodeCity(loaded.city) == encoded);
    return true;
}

bool TestCityEncoding()
{
    auto city = std::make_unique<sc2k::sim::CityModel>();
    city->altm[0] = 0x1234;
    city->altm.back() = 0xff80;
    for (std::size_t i = 0; i < city->xter.size(); ++i)
        city->xter[i] = static_cast<std::uint8_t>(i);
    std::fill_n(city->xbld.begin(), 129, 0xab);
    city->xbit.back() = 0xff;
    const auto bytes = CityFile::EncodeCity(*city);
    // No CNAM. MISC starts at 12 with an eight-byte header and a 128-byte repeat.
    CHECK(bytes.size() > 21 && bytes[20] == 255 && bytes[21] == 0);
    CHECK(CheckCityRoundTrip(*city));
    city->xund.emplace();
    city->xund->back() = 0x7f;
    return CheckCityRoundTrip(*city);
}

bool TestGoldenWin95()
{
#ifdef SC2K_DEMO_DIR
    const fs::path path = fs::path(SC2K_DEMO_DIR) / "DEMOCITY.SC2";
    std::error_code ec;
    if (!fs::exists(path, ec)) {
        std::printf("SKIP: Win95 demo city not found at %s\n",
                    path.string().c_str());
        return true;
    }

    const CityFileResult result = CityFile::Load(path);
    if (!result.ok) {
        std::fprintf(stderr, "Win95 golden load failed: %s\n",
                     result.error.Format().c_str());
        return false;
    }
    CHECK(result.city.chunkCount == 21);
    CHECK(result.city.name == "DEMOCITY");
    CHECK(result.city.altm.size() == 128 * 128);
    CHECK(result.city.xter.size() == 128 * 128);
    CHECK(GoldenRetainedLayers(result.city));
    CHECK(CheckCityRoundTrip(result.city));
    return GoldenTiles(result.city);
#else
    std::printf("SKIP: SC2K_DEMO_DIR is not defined\n");
    return true;
#endif
}

fs::path MacCityPath()
{
    if (const char* env = std::getenv("SC2K_MAC_CITY")) {
        if (*env)
            return fs::path(env);
    }
#ifdef SC2K_MAC_CITY_DEFAULT
    return fs::path(SC2K_MAC_CITY_DEFAULT);
#else
    return {};
#endif
}

bool TestGoldenMacDos()
{
    const fs::path path = MacCityPath();
    std::error_code ec;
    if (path.empty() || !fs::exists(path, ec)) {
        std::printf("SKIP: Mac/DOS demo city not found%s%s\n",
                    path.empty() ? "" : " at ",
                    path.empty() ? "" : path.string().c_str());
        return true;
    }

    const CityFileResult result = CityFile::Load(path);
    if (!result.ok) {
        std::fprintf(stderr, "Mac/DOS golden load failed: %s\n",
                     result.error.Format().c_str());
        return false;
    }
    CHECK(result.city.chunkCount == 20);
    CHECK(result.city.name.empty());
    CHECK(CheckCityRoundTrip(result.city));
    return GoldenTiles(result.city);
}

} // namespace

int RunCityFileTests()
{
    struct TestCase
    {
        const char* name;
        bool (*run)();
    };
    const TestCase tests[] = {
        {"scenario metadata", TestScenarioMetadata},
        {"owned buffer entry", TestOwnedBufferEntry},
        {"retained layers and presence", TestRetainedLayersAndPresence},
        {"late layer failure is transactional", TestLateLayerFailureIsTransactional},
        {"minimal container without CNAM", TestMinimalContainerWithoutCnam},
        {"minimal container with CNAM", TestMinimalContainerWithCnam},
        {"optional pad after odd chunk", TestOptionalPadAfterOddChunk},
        {"odd chunk without pad", TestOddChunkWithoutPad},
        {"pad before unknown chunk", TestPadBeforeUnknownChunk},
        {"trailing pad after odd chunk", TestTrailingPadAfterOddChunk},
        {"malformed pad", TestMalformedPad},
        {"RLE literal and repeat", TestRleLiteralAndRepeat},
        {"invalid RLE code 0", TestInvalidRleZero},
        {"invalid RLE code 128", TestInvalidRle128},
        {"truncated RLE literal", TestTruncatedRleLiteral},
        {"truncated RLE repeat", TestTruncatedRleRepeat},
        {"mismatched uncompressed size", TestMismatchedUncompressedSize},
        {"malformed FORM size", TestMalformedFormSize},
        {"wrong FORM type", TestWrongFormType},
        {"file too short", TestTooShort},
        {"truncated chunk header", TestTruncatedChunkHeader},
        {"truncated chunk payload", TestTruncatedChunkPayload},
        {"Format sanitizes chunk ID", TestFormatSanitizesChunkId},
        {"missing file", TestMissingFile},
        {"SC2 city encoding", TestCityEncoding},
        {"golden Win95 DEMOCITY.SC2", TestGoldenWin95},
        {"golden Mac/DOS DEMOCITY.SC2", TestGoldenMacDos},
    };

    int failures = 0;
    for (const TestCase& test : tests) {
        if (!test.run()) {
            std::fprintf(stderr, "cityfile: FAILED %s\n", test.name);
            ++failures;
        }
    }

    std::printf("cityfile: %zu tests, %d failed\n", std::size(tests), failures);
    return failures == 0 ? 0 : 1;
}
