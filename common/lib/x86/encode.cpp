#include <scc/platform/x86.hpp>

#include <algorithm>
#include <limits>
#include <utility>
#include <vector>

namespace scc::platform::x86
{
    namespace
    {
        struct RelativeFixup
        {
            size_t Offset{};
            uint8_t Width{};
            uint64_t Target{};
        };

        [[nodiscard]] bool register_requires_rex(const Operand &operand)
        {
            return operand.Register >= 8 ||
                   (operand.RegisterWidth == 8 && operand.Register >= 4 && !operand.HighByteRegister);
        }

        [[nodiscard]] toolkit::result<> validate_register(const Operand &operand, const uint8_t bit_width)
        {
            if (operand.Kind != OperandKind::REGISTER)
                return toolkit::make_error("operand is not a register");
            if (operand.Register > 15)
                return toolkit::make_error("register code {} exceeds 15", operand.Register);
            if (bit_width != 64 && operand.Register > 7)
                return toolkit::make_error("extended registers require 64-bit mode");
            if (operand.HighByteRegister && (operand.RegisterWidth != 8 || operand.Register > 3))
                return toolkit::make_error("high-byte registers must use an 8-bit register code from 0 to 3");
            if (bit_width != 64 && operand.RegisterWidth == 8 &&
                operand.Register >= 4 && !operand.HighByteRegister)
                return toolkit::make_error("low-byte registers SPL, BPL, SIL, and DIL require 64-bit mode");
            return {};
        }

        [[nodiscard]] toolkit::result<uint8_t> get_register_code(
            const std::span<const Operand> operands,
            const size_t operand_index)
        {
            if (operand_index >= operands.size())
                return toolkit::make_error("register operand index {} is out of range", operand_index);
            const auto &operand = operands[operand_index];
            if (operand.Kind != OperandKind::REGISTER)
                return toolkit::make_error("operand {} must be a register", operand_index);
            if (operand.Register > 15)
                return toolkit::make_error("register code {} exceeds the x86 register range", operand.Register);
            return operand.Register;
        }

        [[nodiscard]] bool fits_signed(const int64_t value, const uint8_t width)
        {
            if (width == 64)
                return true;
            const auto minimum = -(int64_t{ 1 } << (width - 1));
            const auto maximum = (int64_t{ 1 } << (width - 1)) - 1;
            return value >= minimum && value <= maximum;
        }

        [[nodiscard]] toolkit::result<> append_signed(
            std::vector<uint8_t> &bytes,
            const int64_t value,
            const uint8_t size)
        {
            if (size == 0 || size > 8)
                return toolkit::make_error("invalid signed immediate size {}", size);
            if (size < 8 && !fits_signed(value, size * 8))
                return toolkit::make_error("signed value {} does not fit in {} bytes", value, size);
            const auto bits = static_cast<uint64_t>(value);
            for (uint8_t i = 0; i < size; ++i)
                bytes.push_back(static_cast<uint8_t>(bits >> (i * 8)));
            return {};
        }

        [[nodiscard]] toolkit::result<> append_unsigned(
            std::vector<uint8_t> &bytes,
            const uint64_t value,
            const uint8_t size)
        {
            if (size == 0 || size > 8)
                return toolkit::make_error("invalid unsigned immediate size {}", size);
            if (size < 8 && value >= (uint64_t{ 1 } << (size * 8)))
                return toolkit::make_error("unsigned value {} does not fit in {} bytes", value, size);
            for (uint8_t i = 0; i < size; ++i)
                bytes.push_back(static_cast<uint8_t>(value >> (i * 8)));
            return {};
        }

        [[nodiscard]] toolkit::result<> encode_memory(
            std::vector<uint8_t> &bytes,
            const uint8_t reg,
            const MemoryOperand &memory,
            const uint8_t address_width,
            const uint8_t bit_width,
            bool &rex_b,
            bool &rex_x,
            std::vector<RelativeFixup> &fixups)
        {
            if (memory.Scale != 1 && memory.Scale != 2 && memory.Scale != 4 && memory.Scale != 8)
                return toolkit::make_error("invalid x86 memory scale {}", memory.Scale);
            if (!memory.HasIndexRegister && memory.Scale != 1)
                return toolkit::make_error("x86 memory scale requires an index register");

            if (memory.RIPRelative)
            {
                if (address_width != 64 || memory.HasBaseRegister || memory.HasIndexRegister)
                    return toolkit::make_error("RIP-relative addressing requires a 64-bit address and no base/index");
                bytes.push_back(static_cast<uint8_t>(((reg & 7) << 3) | 5));
                fixups.push_back({ .Offset = bytes.size(), .Width = 4, .Target = memory.RIPRelativeTarget });
                bytes.resize(bytes.size() + 4);
                return {};
            }

            if (address_width == 16)
            {
                if (memory.HasIndexRegister && memory.Scale != 1)
                    return toolkit::make_error("16-bit addressing does not support scaled indexes");
                uint8_t rm{};
                if (memory.HasBaseRegister && memory.HasIndexRegister)
                {
                    const auto base = memory.BaseRegister;
                    const auto index = memory.IndexRegister;
                    if ((base == 3 && index == 6) || (base == 6 && index == 3)) rm = 0;
                    else if ((base == 3 && index == 7) || (base == 7 && index == 3)) rm = 1;
                    else if ((base == 5 && index == 6) || (base == 6 && index == 5)) rm = 2;
                    else if ((base == 5 && index == 7) || (base == 7 && index == 5)) rm = 3;
                    else return toolkit::make_error("invalid 16-bit base/index register combination");
                }
                else if (memory.HasBaseRegister || memory.HasIndexRegister)
                {
                    const auto code = memory.HasBaseRegister ? memory.BaseRegister : memory.IndexRegister;
                    if (code == 6) rm = 4;
                    else if (code == 7) rm = 5;
                    else if (code == 5) rm = 6;
                    else if (code == 3) rm = 7;
                    else return toolkit::make_error("invalid 16-bit address register {}", code);
                }
                else
                {
                    bytes.push_back(static_cast<uint8_t>(((reg & 7) << 3) | 6));
                    return append_unsigned(bytes, static_cast<uint16_t>(memory.Displacement), 2);
                }

                uint8_t mod{};
                if (memory.Displacement == 0 && rm != 6) mod = 0;
                else if (fits_signed(memory.Displacement, 8)) mod = 1;
                else mod = 2;
                bytes.push_back(static_cast<uint8_t>((mod << 6) | ((reg & 7) << 3) | rm));
                if (mod == 1) return append_signed(bytes, memory.Displacement, 1);
                if (mod == 2) return append_signed(bytes, memory.Displacement, 2);
                return {};
            }

            if (address_width != 32 && address_width != 64)
                return toolkit::make_error("unsupported x86 address width {}", address_width);
            const auto base = memory.HasBaseRegister ? memory.BaseRegister : 0;
            const auto index = memory.HasIndexRegister ? memory.IndexRegister : 0;
            if ((memory.HasBaseRegister && base > 15) || (memory.HasIndexRegister && index > 15))
                return toolkit::make_error("x86 memory register code exceeds 15");
            if (memory.HasIndexRegister && (index & 7) == 4 && index < 8)
                return toolkit::make_error("rsp cannot be used as an x86 index register");

            rex_b = memory.HasBaseRegister && base >= 8;
            rex_x = memory.HasIndexRegister && index >= 8;
            const bool needs_sib = memory.HasIndexRegister ||
                                   (memory.HasBaseRegister && (base & 7) == 4) ||
                                   (!memory.HasBaseRegister && bit_width == 64);
            const auto rm = static_cast<uint8_t>(needs_sib ? 4 : memory.HasBaseRegister ? base & 7 : 5);
            uint8_t mod{};
            uint8_t displacement_size{};
            if (!memory.HasBaseRegister)
            {
                mod = 0;
                displacement_size = 4;
            }
            else if (memory.Displacement == 0 && (base & 7) != 5)
                mod = 0;
            else if (fits_signed(memory.Displacement, 8))
            {
                mod = 1;
                displacement_size = 1;
            }
            else
            {
                mod = 2;
                displacement_size = 4;
            }

            bytes.push_back(static_cast<uint8_t>((mod << 6) | ((reg & 7) << 3) | rm));
            if (needs_sib)
            {
                const auto scale_bits = memory.Scale == 1 ? 0 : memory.Scale == 2 ? 1 : memory.Scale == 4 ? 2 : 3;
                const auto index_bits = memory.HasIndexRegister ? index & 7 : 4;
                const auto base_bits = memory.HasBaseRegister ? base & 7 : 5;
                bytes.push_back(static_cast<uint8_t>((scale_bits << 6) | (index_bits << 3) | base_bits));
            }
            if (displacement_size == 1)
                return append_signed(bytes, memory.Displacement, 1);
            if (displacement_size == 4)
            {
                if (!memory.HasBaseRegister && address_width == 32)
                    return append_unsigned(bytes, static_cast<uint32_t>(memory.Displacement), 4);
                return append_signed(bytes, memory.Displacement, 4);
            }
            if (memory.HasBaseRegister && (base & 7) == 5)
                return append_signed(bytes, 0, 1);
            return {};
        }
    }

    toolkit::result<std::vector<uint8_t>> EncodeInstruction(
        const InstructionEncoding &encoding,
        const std::span<const Operand> operands,
        const uint8_t bit_width,
        const uint64_t address)
    {
        if (!encoding.Variants.empty())
        {
            std::vector<EncodingVariant> variants;
            if (!encoding.Operations.empty() || !encoding.Prefixes.empty() || encoding.RexW ||
                encoding.OperandSizeOverride || encoding.OperandWidth != 0)
                variants.push_back(static_cast<const EncodingVariant &>(encoding));
            variants.insert(variants.end(), encoding.Variants.begin(), encoding.Variants.end());

            std::vector<uint8_t> shortest;
            std::string last_error;
            bool found{};
            for (const auto &variant : variants)
            {
                InstructionEncoding candidate;
                candidate.Prefixes = variant.Prefixes;
                candidate.Operations = variant.Operations;
                candidate.RexW = variant.RexW;
                candidate.OperandSizeOverride = variant.OperandSizeOverride;
                candidate.OperandWidth = variant.OperandWidth;

                auto result = EncodeInstruction(candidate, operands, bit_width, address);
                if (!result)
                {
                    last_error = result.error();
                    continue;
                }
                if (!found || result.value().size() < shortest.size())
                {
                    shortest = std::move(result.value());
                    found = true;
                }
            }

            if (!found)
                return toolkit::make_error(
                    "no x86 encoding variant can represent the supplied operands: {}", last_error);
            return shortest;
        }

        if (bit_width != 16 && bit_width != 32 && bit_width != 64)
            return toolkit::make_error("unsupported x86 execution mode {}", bit_width);
        if (encoding.Operations.empty())
            return toolkit::make_error("x86 instruction encoding has no operations");

        std::vector<uint8_t> bytes;
        std::vector<RelativeFixup> fixups;
        bool rex_r{};
        bool rex_x{};
        bool rex_b{};
        bool requires_rex = encoding.RexW;
        bool has_high_byte_register{};

        for (const auto &operation : encoding.Operations)
        {
            if (operation.Kind == EncodingOperationKind::OPCODE_PLUS_REGISTER)
            {
                auto code = get_register_code(operands, operation.OperandIndex);
                if (!code) return std::move(code);
                auto validation = validate_register(operands[operation.OperandIndex], bit_width);
                if (!validation) return std::move(validation);
                has_high_byte_register |= operands[operation.OperandIndex].HighByteRegister;
                rex_b |= code.value() >= 8;
                requires_rex |= register_requires_rex(operands[operation.OperandIndex]);
            }
            else if (operation.Kind == EncodingOperationKind::MOD_RM)
            {
                if (!operation.RegFieldIsOpcodeExtension)
                {
                    auto code = get_register_code(operands, operation.RegOperandIndex);
                    if (!code) return std::move(code);
                    auto validation = validate_register(operands[operation.RegOperandIndex], bit_width);
                    if (!validation) return std::move(validation);
                    rex_r |= code.value() >= 8;
                    requires_rex |= register_requires_rex(operands[operation.RegOperandIndex]);
                    has_high_byte_register |= operands[operation.RegOperandIndex].HighByteRegister;
                }
                if (operation.RmOperandIndex >= operands.size())
                    return toolkit::make_error("ModRM r/m operand index {} is out of range", operation.RmOperandIndex);
                const auto &rm_operand = operands[operation.RmOperandIndex];
                if (rm_operand.Kind == OperandKind::REGISTER)
                {
                    auto validation = validate_register(rm_operand, bit_width);
                    if (!validation) return std::move(validation);
                    rex_b |= rm_operand.Register >= 8;
                    requires_rex |= register_requires_rex(rm_operand);
                    has_high_byte_register |= rm_operand.HighByteRegister;
                }
                else if (rm_operand.Kind == OperandKind::MEMORY)
                {
                    requires_rex |= (rm_operand.Memory.HasBaseRegister && rm_operand.Memory.BaseRegister >= 8) ||
                                    (rm_operand.Memory.HasIndexRegister && rm_operand.Memory.IndexRegister >= 8);
                    if (bit_width != 64 &&
                        ((rm_operand.Memory.HasBaseRegister && rm_operand.Memory.BaseRegister >= 8) ||
                         (rm_operand.Memory.HasIndexRegister && rm_operand.Memory.IndexRegister >= 8)))
                        return toolkit::make_error("extended registers require 64-bit mode");
                    rex_b |= rm_operand.Memory.HasBaseRegister && rm_operand.Memory.BaseRegister >= 8;
                    rex_x |= rm_operand.Memory.HasIndexRegister && rm_operand.Memory.IndexRegister >= 8;
                }
                else
                    return toolkit::make_error("ModRM r/m operand {} must be a register or memory", operation.RmOperandIndex);
            }
        }

        if (has_high_byte_register && requires_rex)
            return toolkit::make_error("high-byte registers cannot be encoded when a REX prefix is required");
        if (encoding.RexW && bit_width != 64)
            return toolkit::make_error("REX.W is only available in 64-bit mode");
        if (encoding.OperandWidth != 0 &&
            encoding.OperandWidth != 8 && encoding.OperandWidth != 16 &&
            encoding.OperandWidth != 32 && encoding.OperandWidth != 64)
            return toolkit::make_error("invalid x86 operand width {}", encoding.OperandWidth);
        if (encoding.OperandWidth == 64 && bit_width != 64)
            return toolkit::make_error("64-bit operands require 64-bit mode");
        if (encoding.RexW && encoding.OperandWidth != 0 && encoding.OperandWidth != 64)
            return toolkit::make_error("REX.W conflicts with the selected operand width");

        uint8_t segment_prefix{};
        uint8_t address_width{};
        for (const auto &operand : operands)
        {
            if (operand.Kind != OperandKind::MEMORY)
                continue;
            if (operand.Memory.SegmentPrefix != 0)
            {
                if (segment_prefix != 0 && segment_prefix != operand.Memory.SegmentPrefix)
                    return toolkit::make_error("an instruction cannot use conflicting segment overrides");
                segment_prefix = operand.Memory.SegmentPrefix;
            }
            if (operand.Memory.AddressWidth != 0)
            {
                if (address_width != 0 && address_width != operand.Memory.AddressWidth)
                    return toolkit::make_error("an instruction cannot use conflicting address widths");
                address_width = operand.Memory.AddressWidth;
            }
        }
        if (address_width == 0)
            address_width = bit_width;

        const auto default_operand_width = bit_width == 16 ? 16 : 32;
        const bool operand_size_override = encoding.OperandSizeOverride ||
            (encoding.OperandWidth != 0 && encoding.OperandWidth != 8 &&
             encoding.OperandWidth != default_operand_width && encoding.OperandWidth != 64);

        std::vector<uint8_t> prefixes = encoding.Prefixes;
        if (std::any_of(prefixes.begin(), prefixes.end(), [](const uint8_t prefix)
            {
                return prefix >= 0x40 && prefix <= 0x4F;
            }))
            return toolkit::make_error("REX prefixes are generated by the x86 encoder and cannot be supplied explicitly");
        if (segment_prefix != 0 && std::find(prefixes.begin(), prefixes.end(), segment_prefix) == prefixes.end())
            prefixes.push_back(segment_prefix);
        if (operand_size_override && std::find(prefixes.begin(), prefixes.end(), 0x66) == prefixes.end())
            prefixes.push_back(0x66);
        if (address_width != bit_width)
        {
            const bool valid_override = (bit_width == 16 && address_width == 32) ||
                                        (bit_width == 32 && address_width == 16) ||
                                        (bit_width == 64 && address_width == 32);
            if (!valid_override)
                return toolkit::make_error("address width {} cannot be selected in {}-bit mode", address_width, bit_width);
            if (std::find(prefixes.begin(), prefixes.end(), 0x67) == prefixes.end())
                prefixes.push_back(0x67);
        }
        bytes.insert(bytes.end(), prefixes.begin(), prefixes.end());

        const bool rex_w = encoding.RexW || encoding.OperandWidth == 64;
        const bool emit_rex = bit_width == 64 && (requires_rex || rex_r || rex_x || rex_b || rex_w);
        if (emit_rex)
            bytes.push_back(static_cast<uint8_t>(0x40 | (rex_w ? 8 : 0) |
                                                 (rex_r ? 4 : 0) | (rex_x ? 2 : 0) | (rex_b ? 1 : 0)));

        for (const auto &operation : encoding.Operations)
        {
            switch (operation.Kind)
            {
            case EncodingOperationKind::BYTE:
                bytes.push_back(operation.Value);
                break;
            case EncodingOperationKind::OPCODE_PLUS_REGISTER:
            {
                auto code = get_register_code(operands, operation.OperandIndex);
                if (!code) return std::move(code);
                if (operation.Value > 0xF8)
                    return toolkit::make_error("opcode-plus-register base {} would overflow an opcode byte", operation.Value);
                bytes.push_back(static_cast<uint8_t>(operation.Value + (code.value() & 7)));
                break;
            }
            case EncodingOperationKind::MOD_RM:
            {
                uint8_t reg{};
                if (operation.RegFieldIsOpcodeExtension)
                {
                    if (operation.RegFieldOpcodeExtension > 7)
                        return toolkit::make_error("ModRM opcode extension {} exceeds 7", operation.RegFieldOpcodeExtension);
                    reg = operation.RegFieldOpcodeExtension;
                }
                else
                {
                    auto code = get_register_code(operands, operation.RegOperandIndex);
                    if (!code) return std::move(code);
                    reg = code.value();
                }
                const auto &rm_operand = operands[operation.RmOperandIndex];
                if (rm_operand.Kind == OperandKind::REGISTER)
                    bytes.push_back(static_cast<uint8_t>(0xC0 | ((reg & 7) << 3) | (rm_operand.Register & 7)));
                else
                {
                    bool memory_rex_b{};
                    bool memory_rex_x{};
                    const auto memory_address_width = rm_operand.Memory.AddressWidth == 0
                        ? address_width
                        : rm_operand.Memory.AddressWidth;
                    auto memory_result = encode_memory(
                        bytes, reg, rm_operand.Memory, memory_address_width, bit_width,
                        memory_rex_b, memory_rex_x, fixups);
                    if (!memory_result) return std::move(memory_result);
                    if (memory_rex_b != (rm_operand.Memory.HasBaseRegister && rm_operand.Memory.BaseRegister >= 8) ||
                        memory_rex_x != (rm_operand.Memory.HasIndexRegister && rm_operand.Memory.IndexRegister >= 8))
                        return toolkit::make_error("inconsistent REX address bits");
                }
                break;
            }
            case EncodingOperationKind::IMMEDIATE:
            {
                if (operation.OperandIndex >= operands.size())
                    return toolkit::make_error("immediate operand index {} is out of range", operation.OperandIndex);
                if (operation.ImmediateSize == 0 || operation.ImmediateSize > 8)
                    return toolkit::make_error("invalid immediate size {}", operation.ImmediateSize);
                const auto &operand = operands[operation.OperandIndex];
                if (operand.Kind != OperandKind::IMMEDIATE && operand.Kind != OperandKind::RELATIVE)
                    return toolkit::make_error("operand {} must be an immediate or relative value", operation.OperandIndex);
                if (operation.Relative || operand.Kind == OperandKind::RELATIVE)
                {
                    if (operand.Kind != OperandKind::RELATIVE)
                        return toolkit::make_error("relative encoding requires a relative operand");
                    fixups.push_back({ .Offset = bytes.size(), .Width = operation.ImmediateSize, .Target = operand.RelativeTarget });
                    bytes.resize(bytes.size() + operation.ImmediateSize);
                }
                else if (operation.ImmediateSigned)
                {
                    auto append_result = append_signed(
                        bytes, static_cast<int64_t>(operand.Immediate), operation.ImmediateSize);
                    if (!append_result) return std::move(append_result);
                }
                else
                {
                    auto append_result = append_unsigned(bytes, operand.Immediate, operation.ImmediateSize);
                    if (!append_result) return std::move(append_result);
                }
                break;
            }
            default:
                return toolkit::make_error("unsupported x86 encoding operation kind");
            }
        }

        if (bytes.size() > 15)
            return toolkit::make_error("x86 instruction exceeds the architectural 15-byte maximum");
        if (address > UINT64_MAX - bytes.size())
            return toolkit::make_error("instruction address overflows while computing relative operands");
        const auto instruction_end = address + bytes.size();
        for (const auto &fixup : fixups)
        {
            const auto target = fixup.Target;
            int64_t displacement{};
            if (target >= instruction_end)
            {
                const auto delta = target - instruction_end;
                if (delta > INT64_MAX)
                    return toolkit::make_error("relative displacement exceeds signed 64-bit range");
                displacement = static_cast<int64_t>(delta);
            }
            else
            {
                const auto delta = instruction_end - target;
                if (delta > uint64_t{ INT64_MAX } + 1)
                    return toolkit::make_error("relative displacement exceeds signed 64-bit range");
                displacement = delta == uint64_t{ INT64_MAX } + 1 ? INT64_MIN : -static_cast<int64_t>(delta);
            }
            if (fixup.Width < 8 && !fits_signed(displacement, fixup.Width * 8))
                return toolkit::make_error("relative displacement {} does not fit in {} bytes", displacement, fixup.Width);
            const auto bits = static_cast<uint64_t>(displacement);
            for (uint8_t i = 0; i < fixup.Width; ++i)
                bytes[fixup.Offset + i] = static_cast<uint8_t>(bits >> (i * 8));
        }

        return bytes;
    }
}
