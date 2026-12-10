#include <scc/encoding.hpp>

#include <limits>

namespace scc::platform
{
    namespace
    {
        [[nodiscard]] uint64_t bit_mask(const uint8_t width)
        {
            return width == 64 ? UINT64_MAX : (uint64_t{ 1 } << width) - 1;
        }

        [[nodiscard]] toolkit::result<int64_t> get_field_value(
            const EncodingField &field,
            const std::span<const EncodingOperand> operands,
            const uint64_t instructionAddress,
            const size_t instructionSize)
        {
            if (field.Source == EncodingValueSource::Constant)
            {
                if (field.Constant > INT64_MAX)
                    return toolkit::make_error("constant encoding value exceeds signed 64-bit range");
                return static_cast<int64_t>(field.Constant);
            }

            if (field.OperandIndex >= operands.size())
                return toolkit::make_error(
                    "encoding operand index {} is outside range [0;{})",
                    field.OperandIndex,
                    operands.size());

            const auto &operand = operands[field.OperandIndex];

            switch (field.Source)
            {
            case EncodingValueSource::Register:
                if (operand.Register > INT64_MAX)
                    return toolkit::make_error("register encoding value exceeds signed 64-bit range");
                return static_cast<int64_t>(operand.Register);
            case EncodingValueSource::Immediate:
                return operand.Immediate;
            case EncodingValueSource::MemoryBase:
                if (!operand.HasMemoryBase)
                    return toolkit::make_error("encoding requires a memory base register");
                if (operand.MemoryBase > INT64_MAX)
                    return toolkit::make_error("memory base encoding value exceeds signed 64-bit range");
                return static_cast<int64_t>(operand.MemoryBase);
            case EncodingValueSource::MemoryIndex:
                if (!operand.HasMemoryIndex)
                    return toolkit::make_error("encoding requires a memory index register");
                if (operand.MemoryIndex > INT64_MAX)
                    return toolkit::make_error("memory index encoding value exceeds signed 64-bit range");
                return static_cast<int64_t>(operand.MemoryIndex);
            case EncodingValueSource::MemoryDisplacement:
                return operand.MemoryDisplacement;
            case EncodingValueSource::Relative:
            {
                if (instructionSize > UINT64_MAX - instructionAddress ||
                    field.PCRelativeBaseOffset > UINT64_MAX - instructionAddress - instructionSize)
                    return toolkit::make_error("PC-relative base address overflows the address space");

                const auto pc = instructionAddress + instructionSize + field.PCRelativeBaseOffset;
                if (operand.Immediate >= 0)
                {
                    const auto target = static_cast<uint64_t>(operand.Immediate);
                    if (target >= pc)
                    {
                        const auto delta = target - pc;
                        if (delta > INT64_MAX)
                            return toolkit::make_error("PC-relative displacement exceeds signed 64-bit range");
                        return static_cast<int64_t>(delta);
                    }

                    const auto delta = pc - target;
                    if (delta > uint64_t{ INT64_MAX } + 1)
                        return toolkit::make_error("PC-relative displacement exceeds signed 64-bit range");
                    return delta == uint64_t{ INT64_MAX } + 1 ? INT64_MIN : -static_cast<int64_t>(delta);
                }

                if (pc > static_cast<uint64_t>(INT64_MAX) ||
                    operand.Immediate < INT64_MIN + static_cast<int64_t>(pc))
                    return toolkit::make_error("PC-relative displacement exceeds signed 64-bit range");
                return operand.Immediate - static_cast<int64_t>(pc);
            }
            case EncodingValueSource::Constant:
                break;
            }

            return toolkit::make_error("unsupported encoding value source");
        }
    }

    toolkit::result<std::vector<uint8_t>> EncodeInstruction(
        const InstructionEncoding &encoding,
        const std::span<const EncodingOperand> operands,
        const uint64_t instructionAddress,
        const TargetEndianness endianness)
    {
        size_t instructionSize{};
        for (const auto &unit : encoding.Units)
        {
            if (unit.BitWidth == 0 || unit.BitWidth > 64 || unit.BitWidth % 8 != 0)
                return toolkit::make_error(
                    "invalid encoding unit width {}, expected a non-zero byte multiple up to 64",
                    unit.BitWidth);
            instructionSize += unit.BitWidth / 8;
        }

        std::vector<uint8_t> result;

        for (const auto &unit : encoding.Units)
        {
            if (unit.BitWidth == 0 || unit.BitWidth > 64 || unit.BitWidth % 8 != 0)
                return toolkit::make_error(
                    "invalid encoding unit width {}, expected a non-zero byte multiple up to 64",
                    unit.BitWidth);

            const auto byteWidth = unit.BitWidth / 8;
            auto value = unit.Value & bit_mask(unit.BitWidth);
            uint64_t written{};

            for (const auto &field : unit.Fields)
            {
                if (field.Width == 0 || field.Width > 64)
                    return toolkit::make_error("invalid encoding field width {}", field.Width);
                if (field.Scale <= 0)
                    return toolkit::make_error("encoding field scale must be positive");

                auto rawResult = get_field_value(field, operands, instructionAddress, instructionSize);
                if (!rawResult)
                    return rawResult.error();

                const auto raw = rawResult.value();
                if (raw % field.Scale != 0)
                    return toolkit::make_error(
                        "encoding value {} is not aligned to scale {}",
                        raw,
                        field.Scale);

                const auto scaled = raw / field.Scale;
                if (field.Signed)
                {
                    const auto minimum = field.Width == 64 ? INT64_MIN : -(int64_t{ 1 } << (field.Width - 1));
                    const auto maximum = field.Width == 64 ? INT64_MAX : (int64_t{ 1 } << (field.Width - 1)) - 1;
                    if (scaled < minimum || scaled > maximum)
                        return toolkit::make_error(
                            "signed encoding value {} does not fit in {} bits",
                            scaled,
                            field.Width);
                }
                else if (scaled < 0 || static_cast<uint64_t>(scaled) > bit_mask(field.Width))
                {
                    return toolkit::make_error(
                        "unsigned encoding value {} does not fit in {} bits",
                        scaled,
                        field.Width);
                }

                const auto source = static_cast<uint64_t>(scaled) & bit_mask(field.Width);
                const auto slices = field.Slices.empty()
                    ? std::vector<EncodingBitSlice>{ { 0, 0, field.Width } }
                    : field.Slices;

                uint64_t consumed{};
                for (const auto &slice : slices)
                {
                    if (slice.Width == 0 ||
                        static_cast<unsigned>(slice.SourceOffset) + slice.Width > field.Width ||
                        static_cast<unsigned>(slice.TargetOffset) + slice.Width > unit.BitWidth)
                        return toolkit::make_error("encoding bit slice exceeds its source or target width");

                    const auto sourceMask = bit_mask(slice.Width) << slice.SourceOffset;
                    const auto targetMask = bit_mask(slice.Width) << slice.TargetOffset;
                    if ((consumed & sourceMask) != 0 || (written & targetMask) != 0)
                        return toolkit::make_error("overlapping encoding bit slices");

                    consumed |= sourceMask;
                    written |= targetMask;
                    value = (value & ~targetMask) |
                            (((source >> slice.SourceOffset) & bit_mask(slice.Width)) << slice.TargetOffset);
                }

                if (consumed != bit_mask(field.Width))
                    return toolkit::make_error("encoding slices do not cover the complete field");
            }

            for (uint8_t i = 0; i < byteWidth; ++i)
            {
                const auto shift = endianness == TargetEndianness::LittleEndian
                    ? i * 8
                    : (byteWidth - i - 1) * 8;
                result.push_back(static_cast<uint8_t>(value >> shift));
            }
        }

        return result;
    }
}
