#pragma once
#include <array>
#include <cstdint>
#include <cstddef>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace sc2k::tools {
using CanonicalBytes = std::vector<std::uint8_t>;
// Schema integers are little-endian with explicit widths. Signed values retain
// modulo-2^width bits. Arrays/strings carry uint32 lengths; optionals a 0/1 byte.
class CanonicalEncoder {
public:
    template<class T> void Value(T*) = delete; // Prevent pointer-to-bool encoding.
    void Value(std::nullptr_t) = delete;
    void Value(std::uint8_t value) { bytes_.push_back(value); }
    void Value(std::uint16_t value) { Integer(value, 2); }
    void Value(std::uint32_t value) { Integer(value, 4); }
    void Value(std::uint64_t value) { Integer(value, 8); }
    void Value(std::int8_t value) { Value(static_cast<std::uint8_t>(value)); }
    void Value(std::int16_t value) { Value(static_cast<std::uint16_t>(value)); }
    void Value(std::int32_t value) { Value(static_cast<std::uint32_t>(value)); }
    void Value(std::int64_t value) { Value(static_cast<std::uint64_t>(value)); }
    void Value(bool value) { Value(static_cast<std::uint8_t>(value ? 1 : 0)); }
    void Value(const std::string& value) {
        Length(value.size());
        bytes_.insert(bytes_.end(), value.begin(), value.end());
    }
    template<class T, std::size_t N> void Value(const std::array<T,N>& value) {
        Length(N); for (const auto& item : value) Value(item);
    }
    template<class T> void Value(const std::optional<T>& value) {
        Value(value.has_value()); if (value) Value(*value);
    }
    const CanonicalBytes& Bytes() const { return bytes_; }
private:
    void Length(std::size_t size) {
        if (size > (std::numeric_limits<std::uint32_t>::max)())
            throw std::length_error("canonical field length exceeds uint32");
        Value(static_cast<std::uint32_t>(size));
    }
    void Integer(std::uint64_t value, unsigned width) {
        for (unsigned i = 0; i < width; ++i) bytes_.push_back(static_cast<std::uint8_t>(value >> (i * 8)));
    }
    CanonicalBytes bytes_;
};
} // namespace sc2k::tools
