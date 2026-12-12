#include <scc/assert.hpp>
#include <scc/encoding.hpp>

std::uint64_t scc::ValueExpression::Evaluate(const EncodingInput &input) const
{
    switch (Kind)
    {
    case ExpressionKind::Constant:
        return Constant;
    case ExpressionKind::Operand:
        return input.Operands.at(OperandIndex).Value;
    case ExpressionKind::Property:
    {
        const auto &properties = input.Operands.at(OperandIndex).Properties;
        if (const auto it = properties.find(PropertyId); it != properties.end())
            return it->second;
        return UINT64_C(0);
    }
    case ExpressionKind::Add:
        return Values[0].Evaluate(input) + Values[1].Evaluate(input);
    case ExpressionKind::Subtract:
        return Values[0].Evaluate(input) - Values[1].Evaluate(input);
    case ExpressionKind::Multiply:
        return Values[0].Evaluate(input) * Values[1].Evaluate(input);
    case ExpressionKind::Divide:
        return Values[0].Evaluate(input) / Values[1].Evaluate(input);
    case ExpressionKind::Remainder:
        return Values[0].Evaluate(input) % Values[1].Evaluate(input);
    case ExpressionKind::BitwiseAnd:
        return Values[0].Evaluate(input) & Values[1].Evaluate(input);
    case ExpressionKind::BitwiseOr:
        return Values[0].Evaluate(input) | Values[1].Evaluate(input);
    case ExpressionKind::BitwiseXOr:
        return Values[0].Evaluate(input) ^ Values[1].Evaluate(input);
    case ExpressionKind::BitwiseNot:
        return ~Values[0].Evaluate(input);
    case ExpressionKind::ShiftLeft:
        return Values[0].Evaluate(input) << Values[1].Evaluate(input);
    case ExpressionKind::ShiftRight:
        return Values[0].Evaluate(input) >> Values[1].Evaluate(input);
    case ExpressionKind::SignExtend:
        Error("TODO");
    case ExpressionKind::ZeroExtend:
        Error("TODO");
    case ExpressionKind::Truncate:
        Error("TODO");
    case ExpressionKind::BitExtract:
    {
        const auto value = Values[0].Evaluate(input);
        const auto mask =
            BitWidth == 64
                ? UINT64_MAX
                : (UINT64_C(1) << BitWidth) - UINT64_C(1);
        return (value >> BitOffset) & mask;
    }
    case ExpressionKind::Select:
        return Conditions[0].Evaluate(input) ? Values[0].Evaluate(input) : Values[1].Evaluate(input);
    default:
        Error("TODO");
    }
}

bool scc::ConditionExpression::Evaluate(const EncodingInput &input) const
{
    switch (Kind)
    {
    case ConditionKind::Always:
        return true;
    case ConditionKind::Never:
        return false;
    case ConditionKind::Equal:
        return Values[0].Evaluate(input) == Values[1].Evaluate(input);
    case ConditionKind::NotEqual:
        return Values[0].Evaluate(input) != Values[1].Evaluate(input);
    case ConditionKind::LessThan:
        return Values[0].Evaluate(input) < Values[1].Evaluate(input);
    case ConditionKind::LessEqual:
        return Values[0].Evaluate(input) <= Values[1].Evaluate(input);
    case ConditionKind::GreaterThan:
        return Values[0].Evaluate(input) > Values[1].Evaluate(input);
    case ConditionKind::GreaterEqual:
        return Values[0].Evaluate(input) >= Values[1].Evaluate(input);
    case ConditionKind::And:
        return Conditions[0].Evaluate(input) && Conditions[1].Evaluate(input);
    case ConditionKind::Or:
        return Conditions[0].Evaluate(input) || Conditions[1].Evaluate(input);
    case ConditionKind::Not:
        return !Conditions[0].Evaluate(input);
    case ConditionKind::IsSigned:
        Error("TODO");
    case ConditionKind::IsAligned:
        Error("TODO");
    case ConditionKind::FitsUnsigned:
        Error("TODO");
    case ConditionKind::FitsSigned:
        Error("TODO");
    default:
        Error("TODO");
    }
}

void scc::EncodingNode::Evaluate(
    const EncodingInput &input,
    std::vector<std::uint8_t> &buffer) const
{
    Evaluate(
        input,
        buffer,
        [](auto &&buf, auto &&val)
        {
            buf.push_back(val);
        });
}

void scc::EncodingNode::Evaluate(
    const EncodingInput &input,
    std::vector<std::uint8_t> &buffer,
    const std::size_t offset) const
{
    auto i = offset;
    Evaluate(
        input,
        buffer,
        [&i](auto &&buf, auto &&val)
        {
            buf[i++] = val;
        });
}

void scc::EncodingNode::Evaluate(
    const EncodingInput &input,
    std::vector<std::uint8_t> &buffer,
    const std::function<void(std::vector<std::uint8_t> &, std::uint8_t)> &emit) const
{
    struct
    {
        void operator()(const EncodingSequence &data) const
        {
            for (const auto &node : data.Nodes)
                node.Evaluate(input, buffer, emit);
        }

        void operator()(const EncodingChoice &data) const
        {
            for (const auto &[condition, nodes] : data.Alternatives)
            {
                if (!condition.Evaluate(input))
                    continue;

                for (const auto &node : nodes)
                    node.Evaluate(input, buffer, emit);
                break;
            }
        }

        void operator()(const EncodingEmit &data) const
        {
            const auto source = data.Value.Evaluate(input);

            std::uint64_t value;
            if (data.Mappings.empty())
            {
                value = source;
            }
            else
            {
                value = {};
                for (
                    const auto &[
                        left_shift,
                        right_shift,
                        bit_width
                    ] : data.Mappings
                )
                {
                    const auto range_mask =
                        bit_width == 64
                            ? UINT64_MAX
                            : (UINT64_C(1) << bit_width) - UINT64_C(1);
                    const auto range_source = ((source >> left_shift) & range_mask) << right_shift;

                    value |= range_source;
                }
            }

            const auto mask =
                data.BitWidth == 64
                    ? UINT64_MAX
                    : (UINT64_C(1) << data.BitWidth) - UINT64_C(1);
            const auto masked = value & mask;

            const auto byte_count = (data.BitWidth + 7) / 8;
            for (std::size_t i{}; i < byte_count; ++i)
                emit(buffer, static_cast<std::uint8_t>(masked >> (i * 8)));
        }

        const EncodingInput &input;
        std::vector<std::uint8_t> &buffer;
        const std::function<void(std::vector<std::uint8_t> &, std::uint8_t)> &emit;
    }
    visitor
    {
        .input  = input,
        .buffer = buffer,
        .emit   = emit,
    };

    std::visit(visitor, Data);
}

scc::ValueExpression scc::encode::Constant(const std::uint64_t value)
{
    return
    {
        .Kind     = ExpressionKind::Constant,
        .Constant = value,
    };
}

scc::ValueExpression scc::encode::Operand(const std::uint32_t index)
{
    return
    {
        .Kind         = ExpressionKind::Operand,
        .OperandIndex = index,
    };
}

scc::ValueExpression scc::encode::Property(const std::uint32_t operand_index, const std::uint32_t property_id)
{
    return
    {
        .Kind         = ExpressionKind::Property,
        .OperandIndex = operand_index,
        .PropertyId   = property_id,
    };
}

scc::ValueExpression scc::encode::Property(const std::uint32_t operand_index, OperandProperty property_id)
{
    return
    {
        .Kind         = ExpressionKind::Property,
        .OperandIndex = operand_index,
        .PropertyId   = static_cast<std::uint32_t>(property_id),
    };
}

scc::ValueExpression scc::encode::Unary(const ExpressionKind kind, ValueExpression value)
{
    return
    {
        .Kind   = kind,
        .Values = { std::move(value) },
    };
}

scc::ValueExpression scc::encode::Binary(const ExpressionKind kind, ValueExpression lhs, ValueExpression rhs)
{
    return
    {
        .Kind   = kind,
        .Values = { std::move(lhs), std::move(rhs) },
    };
}

scc::ValueExpression scc::encode::BitwiseAnd(ValueExpression lhs, ValueExpression rhs)
{
    return Binary(
        ExpressionKind::BitwiseAnd,
        std::move(lhs),
        std::move(rhs)
    );
}

scc::ValueExpression scc::encode::BitwiseOr(ValueExpression lhs, ValueExpression rhs)
{
    return Binary(
        ExpressionKind::BitwiseOr,
        std::move(lhs),
        std::move(rhs)
    );
}

scc::ValueExpression scc::encode::BitwiseXOr(ValueExpression lhs, ValueExpression rhs)
{
    return Binary(
        ExpressionKind::BitwiseXOr,
        std::move(lhs),
        std::move(rhs)
    );
}

scc::ValueExpression scc::encode::BitwiseAnd(ValueExpression lhs, const std::uint64_t rhs)
{
    return Binary(
        ExpressionKind::BitwiseAnd,
        std::move(lhs),
        Constant(rhs)
    );
}

scc::ValueExpression scc::encode::BitwiseOr(ValueExpression lhs, const std::uint64_t rhs)
{
    return Binary(
        ExpressionKind::BitwiseOr,
        std::move(lhs),
        Constant(rhs)
    );
}

scc::ValueExpression scc::encode::BitwiseXOr(ValueExpression lhs, const std::uint64_t rhs)
{
    return Binary(
        ExpressionKind::BitwiseXOr,
        std::move(lhs),
        Constant(rhs)
    );
}

scc::ValueExpression scc::encode::BitwiseAnd(const std::uint64_t lhs, ValueExpression rhs)
{
    return Binary(
        ExpressionKind::BitwiseAnd,
        Constant(lhs),
        std::move(rhs)
    );
}

scc::ValueExpression scc::encode::BitwiseOr(const std::uint64_t lhs, ValueExpression rhs)
{
    return Binary(
        ExpressionKind::BitwiseOr,
        Constant(lhs),
        std::move(rhs)
    );
}

scc::ValueExpression scc::encode::BitwiseXOr(const std::uint64_t lhs, ValueExpression rhs)
{
    return Binary(
        ExpressionKind::BitwiseXOr,
        Constant(lhs),
        std::move(rhs)
    );
}

scc::ValueExpression scc::encode::ShiftLeft(ValueExpression lhs, ValueExpression rhs)
{
    return Binary(
        ExpressionKind::ShiftLeft,
        std::move(lhs),
        std::move(rhs)
    );
}

scc::ValueExpression scc::encode::ShiftRight(ValueExpression lhs, ValueExpression rhs)
{
    return Binary(
        ExpressionKind::ShiftRight,
        std::move(lhs),
        std::move(rhs)
    );
}

scc::ValueExpression scc::encode::ShiftLeft(ValueExpression lhs, const std::uint64_t rhs)
{
    return Binary(
        ExpressionKind::ShiftLeft,
        std::move(lhs),
        Constant(rhs)
    );
}

scc::ValueExpression scc::encode::ShiftRight(ValueExpression lhs, const std::uint64_t rhs)
{
    return Binary(
        ExpressionKind::ShiftRight,
        std::move(lhs),
        Constant(rhs)
    );
}

scc::ValueExpression scc::encode::ShiftLeft(const std::uint64_t lhs, ValueExpression rhs)
{
    return Binary(
        ExpressionKind::ShiftLeft,
        Constant(lhs),
        std::move(rhs)
    );
}

scc::ValueExpression scc::encode::ShiftRight(const std::uint64_t lhs, ValueExpression rhs)
{
    return Binary(
        ExpressionKind::ShiftRight,
        Constant(lhs),
        std::move(rhs)
    );
}

scc::ValueExpression scc::encode::BitExtract(
    ValueExpression value,
    const std::uint32_t bit_offset,
    const std::uint32_t bit_width)
{
    return
    {
        .Kind      = ExpressionKind::BitExtract,
        .BitOffset = bit_offset,
        .BitWidth  = bit_width,
        .Values    = { std::move(value) },
    };
}

scc::ValueExpression scc::encode::Select(
    ConditionExpression condition,
    ValueExpression then_value,
    ValueExpression else_value)
{
    return
    {
        .Kind       = ExpressionKind::Select,
        .Values     = { std::move(then_value), std::move(else_value) },
        .Conditions = { std::move(condition) },
    };
}

scc::ValueExpression scc::encode::Select(
    ConditionExpression condition,
    ValueExpression then_value,
    const std::uint64_t else_value)
{
    return
    {
        .Kind       = ExpressionKind::Select,
        .Values     = { std::move(then_value), Constant(else_value) },
        .Conditions = { std::move(condition) },
    };
}

scc::ValueExpression scc::encode::Select(
    ConditionExpression condition,
    const std::uint64_t then_value,
    ValueExpression else_value)
{
    return
    {
        .Kind       = ExpressionKind::Select,
        .Values     = { Constant(then_value), std::move(else_value) },
        .Conditions = { std::move(condition) },
    };
}

scc::ValueExpression scc::encode::Select(
    ConditionExpression condition,
    const std::uint64_t then_value,
    const std::uint64_t else_value)
{
    return
    {
        .Kind       = ExpressionKind::Select,
        .Values     = { Constant(then_value), Constant(else_value) },
        .Conditions = { std::move(condition) },
    };
}

scc::ValueExpression scc::encode::Select(
    const bool condition,
    ValueExpression then_value,
    ValueExpression else_value)
{
    return condition ? std::move(then_value) : std::move(else_value);
}

scc::ValueExpression scc::encode::Select(
    const bool condition,
    ValueExpression then_value,
    const std::uint64_t else_value)
{
    return condition ? std::move(then_value) : Constant(else_value);
}

scc::ValueExpression scc::encode::Select(
    const bool condition,
    const std::uint64_t then_value,
    ValueExpression else_value)
{
    return condition ? Constant(then_value) : std::move(else_value);
}

scc::ValueExpression scc::encode::Select(
    const bool condition,
    const std::uint64_t then_value,
    const std::uint64_t else_value)
{
    return condition ? Constant(then_value) : Constant(else_value);
}

scc::ValueExpression scc::encode::BaseRegister(const std::uint32_t operand_index)
{
    return Property(operand_index, OperandProperty::BaseRegister);
}

scc::ValueExpression scc::encode::IndexRegister(const std::uint32_t operand_index)
{
    return Property(operand_index, OperandProperty::IndexRegister);
}

scc::ValueExpression scc::encode::Scale(const std::uint32_t operand_index)
{
    return Property(operand_index, OperandProperty::Scale);
}

scc::ValueExpression scc::encode::Displacement(const std::uint32_t operand_index)
{
    return Property(operand_index, OperandProperty::Displacement);
}

scc::ConditionExpression scc::encode::HasBaseRegister(const std::uint32_t operand_index)
{
    return Equal(Property(operand_index, OperandProperty::HasBaseRegister), 1);
}

scc::ConditionExpression scc::encode::HasIndexRegister(const std::uint32_t operand_index)
{
    return Equal(Property(operand_index, OperandProperty::HasIndexRegister), 1);
}

scc::ConditionExpression scc::encode::Always()
{
    return
    {
        .Kind = ConditionKind::Always,
    };
}

scc::ConditionExpression scc::encode::Never()
{
    return
    {
        .Kind = ConditionKind::Never,
    };
}

scc::ConditionExpression scc::encode::Equal(ValueExpression lhs, ValueExpression rhs)
{
    return
    {
        .Kind   = ConditionKind::Equal,
        .Values = { std::move(lhs), std::move(rhs) },
    };
}

scc::ConditionExpression scc::encode::Equal(const std::uint64_t lhs, ValueExpression rhs)
{
    return
    {
        .Kind   = ConditionKind::Equal,
        .Values = { Constant(lhs), std::move(rhs) },
    };
}

scc::ConditionExpression scc::encode::Equal(ValueExpression lhs, const std::uint64_t rhs)
{
    return
    {
        .Kind   = ConditionKind::Equal,
        .Values = { std::move(lhs), Constant(rhs) },
    };
}

scc::ConditionExpression scc::encode::NotEqual(ValueExpression lhs, ValueExpression rhs)
{
    return
    {
        .Kind   = ConditionKind::NotEqual,
        .Values = { std::move(lhs), std::move(rhs) },
    };
}

scc::ConditionExpression scc::encode::NotEqual(const std::uint64_t lhs, ValueExpression rhs)
{
    return
    {
        .Kind   = ConditionKind::NotEqual,
        .Values = { Constant(lhs), std::move(rhs) },
    };
}

scc::ConditionExpression scc::encode::NotEqual(ValueExpression lhs, const std::uint64_t rhs)
{
    return
    {
        .Kind   = ConditionKind::NotEqual,
        .Values = { std::move(lhs), Constant(rhs) },
    };
}

scc::ConditionExpression scc::encode::LessThan(ValueExpression lhs, ValueExpression rhs)
{
    return
    {
        .Kind   = ConditionKind::LessThan,
        .Values = { std::move(lhs), std::move(rhs) },
    };
}

scc::ConditionExpression scc::encode::LessThan(const std::uint64_t lhs, ValueExpression rhs)
{
    return
    {
        .Kind   = ConditionKind::LessThan,
        .Values = { Constant(lhs), std::move(rhs) },
    };
}

scc::ConditionExpression scc::encode::LessThan(ValueExpression lhs, const std::uint64_t rhs)
{
    return
    {
        .Kind   = ConditionKind::LessThan,
        .Values = { std::move(lhs), Constant(rhs) },
    };
}

scc::ConditionExpression scc::encode::LessEqual(ValueExpression lhs, ValueExpression rhs)
{
    return
    {
        .Kind   = ConditionKind::LessEqual,
        .Values = { std::move(lhs), std::move(rhs) },
    };
}

scc::ConditionExpression scc::encode::LessEqual(const std::uint64_t lhs, ValueExpression rhs)
{
    return
    {
        .Kind   = ConditionKind::LessEqual,
        .Values = { Constant(lhs), std::move(rhs) },
    };
}

scc::ConditionExpression scc::encode::LessEqual(ValueExpression lhs, const std::uint64_t rhs)
{
    return
    {
        .Kind   = ConditionKind::LessEqual,
        .Values = { std::move(lhs), Constant(rhs) },
    };
}

scc::ConditionExpression scc::encode::GreaterThan(ValueExpression lhs, ValueExpression rhs)
{
    return
    {
        .Kind   = ConditionKind::GreaterThan,
        .Values = { std::move(lhs), std::move(rhs) },
    };
}

scc::ConditionExpression scc::encode::GreaterThan(const std::uint64_t lhs, ValueExpression rhs)
{
    return
    {
        .Kind   = ConditionKind::GreaterThan,
        .Values = { Constant(lhs), std::move(rhs) },
    };
}

scc::ConditionExpression scc::encode::GreaterThan(ValueExpression lhs, const std::uint64_t rhs)
{
    return
    {
        .Kind   = ConditionKind::GreaterThan,
        .Values = { std::move(lhs), Constant(rhs) },
    };
}

scc::ConditionExpression scc::encode::GreaterEqual(ValueExpression lhs, ValueExpression rhs)
{
    return
    {
        .Kind   = ConditionKind::GreaterEqual,
        .Values = { std::move(lhs), std::move(rhs) },
    };
}

scc::ConditionExpression scc::encode::GreaterEqual(const std::uint64_t lhs, ValueExpression rhs)
{
    return
    {
        .Kind   = ConditionKind::GreaterEqual,
        .Values = { Constant(lhs), std::move(rhs) },
    };
}

scc::ConditionExpression scc::encode::GreaterEqual(ValueExpression lhs, const std::uint64_t rhs)
{
    return
    {
        .Kind   = ConditionKind::GreaterEqual,
        .Values = { std::move(lhs), Constant(rhs) },
    };
}

scc::ConditionExpression scc::encode::And(ConditionExpression lhs, ConditionExpression rhs)
{
    return
    {
        .Kind       = ConditionKind::And,
        .Conditions = { std::move(lhs), std::move(rhs) },
    };
}

scc::ConditionExpression scc::encode::And(const bool lhs, ConditionExpression rhs)
{
    return
    {
        .Kind       = ConditionKind::And,
        .Conditions = { lhs ? Always() : Never(), std::move(rhs) },
    };
}

scc::ConditionExpression scc::encode::And(ConditionExpression lhs, const bool rhs)
{
    return
    {
        .Kind       = ConditionKind::And,
        .Conditions = { std::move(lhs), rhs ? Always() : Never() },
    };
}

scc::ConditionExpression scc::encode::Or(ConditionExpression lhs, ConditionExpression rhs)
{
    return
    {
        .Kind       = ConditionKind::Or,
        .Conditions = { std::move(lhs), std::move(rhs) },
    };
}

scc::ConditionExpression scc::encode::Or(const bool lhs, ConditionExpression rhs)
{
    return
    {
        .Kind       = ConditionKind::Or,
        .Conditions = { lhs ? Always() : Never(), std::move(rhs) },
    };
}

scc::ConditionExpression scc::encode::Or(ConditionExpression lhs, const bool rhs)
{
    return
    {
        .Kind       = ConditionKind::Or,
        .Conditions = { std::move(lhs), rhs ? Always() : Never() },
    };
}

scc::ConditionExpression scc::encode::Not(ConditionExpression condition)
{
    return
    {
        .Kind       = ConditionKind::Not,
        .Conditions = { std::move(condition) },
    };
}

scc::ConditionExpression scc::encode::FitsUnsigned(ValueExpression value, const std::uint32_t bit_width)
{
    return
    {
        .Kind     = ConditionKind::FitsUnsigned,
        .BitWidth = bit_width,
        .Values   = { std::move(value) },
    };
}

scc::ConditionExpression scc::encode::FitsSigned(ValueExpression value, const std::uint32_t bit_width)
{
    return
    {
        .Kind     = ConditionKind::FitsSigned,
        .BitWidth = bit_width,
        .Values   = { std::move(value) },
    };
}

scc::EncodingNode scc::encode::Sequence(std::vector<EncodingNode> nodes)
{
    return
    {
        .Data = EncodingSequence
        {
            .Nodes = std::move(nodes),
        },
    };
}

scc::EncodingNode scc::encode::Choice(std::vector<EncodingChoice::Alternative> alternatives)
{
    return
    {
        .Data = EncodingChoice
        {
            .Alternatives = std::move(alternatives),
        },
    };
}

scc::EncodingNode scc::encode::Emit(
    const std::uint32_t bit_width,
    ValueExpression value,
    std::vector<BitMapping> mappings)
{
    return
    {
        .Data = EncodingEmit
        {
            .BitWidth = bit_width,
            .Value    = std::move(value),
            .Mappings = std::move(mappings),
        },
    };
}

scc::EncodingNode scc::encode::Emit(
    const std::uint32_t bit_width,
    const std::uint64_t value,
    std::vector<BitMapping> mappings)
{
    return
    {
        .Data = EncodingEmit
        {
            .BitWidth = bit_width,
            .Value    = Constant(value),
            .Mappings = std::move(mappings),
        },
    };
}
