#pragma once
#include <array>
#include <cstdint>
#include <cstddef>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>
#include <type_traits>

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
    void Value(const CanonicalBytes& value) {
        Length(value.size());bytes_.insert(bytes_.end(),value.begin(),value.end());
    }
    template<class T, std::size_t N> void Value(const std::array<T,N>& value) {
        Length(N); for (const auto& item : value) Value(item);
    }
    template<class T> void Value(const std::optional<T>& value) {
        Value(value.has_value()); if (value) Value(*value);
    }
    void Count(std::uint32_t expected) { Value(expected); }
    void Tag(const std::string& expected) { Value(expected); }
    template<class T> bool Present(const std::optional<T>& value) { Value(value.has_value()); return value.has_value(); }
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
class CanonicalDecodeError : public std::runtime_error {
public:
    explicit CanonicalDecodeError(const char* message) : std::runtime_error(message) {}
};
// Borrows an immutable input for its lifetime. Malformed input throws; callers
// decode into private owners and publish only after Finished().
class CanonicalDecoder {
public:
    explicit CanonicalDecoder(const CanonicalBytes& bytes) : bytes_(bytes) {}
    CanonicalDecoder(CanonicalBytes&&) = delete;
    template<class T, std::enable_if_t<std::is_integral_v<T> && !std::is_same_v<T,bool>,int> = 0>
    void Value(T& value) {
        static_assert(sizeof(T)<=8,"unsupported canonical width");
        Require(sizeof(T));
        using Unsigned=std::make_unsigned_t<T>;
        std::uint64_t bits=0;
        for(unsigned i=0;i<sizeof(T);++i)bits|=std::uint64_t{bytes_[position_++]}<<(i*8);
        const auto raw=static_cast<Unsigned>(bits);
        if constexpr(std::is_signed_v<T>) {
            const auto maximum=static_cast<Unsigned>((std::numeric_limits<T>::max)());
            value=raw<=maximum?static_cast<T>(raw):static_cast<T>(-1-static_cast<T>((std::numeric_limits<Unsigned>::max)()-raw));
        } else value=raw;
    }
    void Value(bool& value) {
        std::uint8_t raw=0;Value(raw);
        if(raw>1)throw CanonicalDecodeError("noncanonical Boolean or presence tag");
        value=raw!=0;
    }
    void Value(std::string& value) {
        std::uint32_t size=0;Value(size);Require(size);
        value.assign(bytes_.begin()+position_,bytes_.begin()+position_+size);position_+=size;
    }
    void Value(CanonicalBytes& value) {
        std::uint32_t size=0;Value(size);Require(size);
        value.assign(bytes_.begin()+position_,bytes_.begin()+position_+size);position_+=size;
    }
    template<class T,std::size_t N> void Value(std::array<T,N>& value) {
        Count(static_cast<std::uint32_t>(N));for(auto& item:value)Value(item);
    }
    template<class T> void Value(std::optional<T>& value) { if(Present(value))Value(*value); }
    template<class T> bool Present(std::optional<T>& value) {
        bool present=false;Value(present);if(present)value.emplace();else value.reset();return present;
    }
    void Count(std::uint32_t expected) {
        std::uint32_t actual=0;Value(actual);
        if(actual!=expected)throw CanonicalDecodeError("unexpected canonical array length");
    }
    void Tag(const std::string& expected) {
        std::string actual;Value(actual);
        if(actual!=expected)throw CanonicalDecodeError("unsupported canonical payload version");
    }
    bool Finished() const { return position_==bytes_.size(); }
private:
    void Require(std::size_t size) const {
        if(size>bytes_.size()-position_)throw CanonicalDecodeError("truncated canonical payload");
    }
    const CanonicalBytes& bytes_;
    std::size_t position_=0;
};
} // namespace sc2k::tools
