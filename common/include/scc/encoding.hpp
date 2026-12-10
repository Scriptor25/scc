#pragma once

#include <scc/target.hpp>

#include <toolkit/result.hxx>

#include <span>

namespace scc::platform
{
    [[nodiscard]] toolkit::result<std::vector<uint8_t>> EncodeInstruction(
        const InstructionEncoding &encoding,
        std::span<const EncodingOperand> operands,
        uint64_t address,
        TargetEndianness endianness);
}
