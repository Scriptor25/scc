#pragma once

#include <scc/target.hpp>

#include <toolkit/result.hxx>

#include <span>

namespace scc::platform::x86
{
    enum class OperandKind
    {
        REGISTER,
        MEMORY,
        IMMEDIATE,
        RELATIVE,
    };

    struct MemoryOperand
    {
        bool HasBaseRegister{};
        uint8_t BaseRegister{};
        bool HasIndexRegister{};
        uint8_t IndexRegister{};
        uint8_t Scale{ 1 };
        uint8_t AddressWidth{};
        int64_t Displacement{};
        bool RIPRelative{};
        uint64_t RIPRelativeTarget{};
        uint8_t SegmentPrefix{};
    };

    struct Operand
    {
        OperandKind Kind{};
        uint8_t Register{};
        uint8_t RegisterWidth{};
        bool HighByteRegister{};
        MemoryOperand Memory;
        uint64_t Immediate{};
        uint64_t RelativeTarget{};
    };

    [[nodiscard]] toolkit::result<std::vector<uint8_t>> EncodeInstruction(
        const InstructionEncoding &encoding,
        std::span<const Operand> operands,
        uint8_t bitWidth,
        uint64_t address = 0);

    toolkit::result<IntermediateRepresentation> CreateIntermediateRepresentation(const Options &options);
    toolkit::result<InstructionSetArchitecture> CreateInstructionSetArchitecture(const Options &options);
}
