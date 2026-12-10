#include <scc/encoding.hpp>

#include <limits>

namespace
{
    using namespace scc::platform;

    toolkit::result<uint64_t> get_value(
        const EncodingField &field,
        std::span<const EncodingOperand> operands,
        const uint64_t address)
    {
        if (field.Source == EncodingValueSource::Constant)
            return field.Constant;

        if (field.OperandIndex >= operands.size())
            return toolkit::make_error(
                "encoding operand index {} outside range [0;{})",
                field.OperandIndex,
                operands.size());

        const auto &operand = operands[field.OperandIndex];

        int64_t value{};

        switch (field.Source)
        {
        case EncodingValueSource::Register:
            return operand.Register;

        case EncodingValueSource::Immediate:
            value = operand.Immediate;
            break;

        case EncodingValueSource::MemoryBase:
            if (!operand.HasMemoryBase)
                return toolkit::make_error("encoding requires a memory base register");
            return operand.MemoryBase;

        case EncodingValueSource::MemoryIndex:
            if (!operand.HasMemoryIndex)
                return toolkit::make_error("encoding requires a memory index register");
            return operand.MemoryIndex;

        case EncodingValueSource::MemoryDisplacement:
            value = operand.MemoryDisplacement;
            break;

        case EncodingValueSource::Relative:
            if (address > static_cast<uint64_t>(std::numeric_limits<int64_t>::max()) -
                              field.PCRelativeBaseOffset)
                return toolkit::make_error("PC-relative base address is out of range");

            if (operand.Immediate < 0 ||
                static_cast<uint64_t>(operand.Immediate) >
                    static_cast<uint64_t>(std::numeric_limits<int64_t>::max()))
                return toolkit::make_error("relative target address is out of range");

            value = operand.Immediate -
                    static_cast<int64_t>(address + field.PCRelativeBaseOffset);
            break;

        case EncodingValueSource::Constant:
            break;
        }

        if (field.Scale <= 0)
            return toolkit::make_error("invalid encoding scale {}", field.Scale);

        if (value % field.Scale != 0)
            return toolkit::make_error(
                "encoding value {} is not aligned to {}",
                value,
                field.Scale);

        value /= field.Scale;

        if (field.Width == 0 || field.Width > 64)
            return toolkit::make_error("invalid encoding field width {}", field.Width);

        if (field.Signed)
        {
            const auto min = field.Width == 64
                                 ? std::numeric_limits<int64_t>::min()
                                 : -(int64_t{ 1 } << (field.Width - 1));
            const auto max = field.Width == 64
                                 ? std::numeric_limits<int64_t>::max()
                                 : (int64_t{ 1 } << (field.Width - 1)) - 1;

            if (value < min || value > max)
                return toolkit::make_error(
                    "encoding value {} does not fit signed {}-bit field",
                    value,
                    field.Width);

            return static_cast<uint64_t>(value);
        }

        if (value < 0)
            return toolkit::make_error("negative value {} in unsigned encoding field", value);

        if (field.Width < 64 &&
            static_cast<uint64_t>(value) >= (uint64_t{ 1 } << field.Width))
            return toolkit::make_error(
                "encoding value {} does not fit unsigned {}-bit field",
                value,
                field.Width);

        return static_cast<uint64_t>(value);
    }
}

toolkit::result<std::vector<uint8_t>> scc::platform::EncodeInstruction(
    const InstructionEncoding &encoding,
    const std::span<const EncodingOperand> operands,
    const uint64_t address,
    const TargetEndianness endianness)
{
    std::vector<uint8_t> buffer;

    for (const auto &unit : encoding.Units)
    {
        if (unit.BitWidth == 0 || unit.BitWidth > 64 || unit.BitWidth % 8 != 0)
            return toolkit::make_error("invalid encoding unit width {}", unit.BitWidth);

        auto value = unit.Value;

        for (const auto &field : unit.Fields)
        {
            if (field.Width == 0 || field.Width > 64 || field.Slices.empty())
                return toolkit::make_error("invalid encoding field");

            auto source = get_value(field, operands, address);
            if (!source)
                return source.error();

            uint64_t source_mask = field.Width == 64
                                       ? std::numeric_limits<uint64_t>::max()
                                       : (uint64_t{ 1 } << field.Width) - 1;
            const auto bits = source.value() & source_mask;

            for (const auto &slice : field.Slices)
            {
                if (slice.Width == 0 ||
                    slice.SourceOffset + slice.Width > field.Width ||
                    slice.TargetOffset + slice.Width > unit.BitWidth)
                    return toolkit::make_error("encoding bit slice is out of range");

                const auto mask = slice.Width == 64
                                      ? std::numeric_limits<uint64_t>::max()
                                      : (uint64_t{ 1 } << slice.Width) - 1;

                const auto target_mask = mask << slice.TargetOffset;
                value = (value & ~target_mask) |
                        (((bits >> slice.SourceOffset) & mask) << slice.TargetOffset);
            }
        }

        const auto byte_count = unit.BitWidth / 8;

        for (uint8_t i = 0; i < byte_count; ++i)
        {
            const auto shift = endianness == TargetEndianness::LittleEndian
                                   ? i * 8
                                   : (byte_count - i - 1) * 8;
            buffer.push_back(static_cast<uint8_t>(value >> shift));
        }
    }

    return buffer;
}
