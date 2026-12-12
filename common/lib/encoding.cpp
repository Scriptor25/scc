#include <scc/encoding.hpp>

scc::ValueExpression scc::encode::Constant(std::uint64_t value)
{
    return
    {
        .Kind     = ExpressionKind::Constant,
        .Constant = value,
    };
}

scc::ValueExpression scc::encode::Operand(std::uint32_t index)
{
    return
    {
        .Kind         = ExpressionKind::Operand,
        .OperandIndex = index,
    };
}

scc::ValueExpression scc::encode::Property(std::uint32_t operand_index, std::uint32_t property_id)
{
    return
    {
        .Kind         = ExpressionKind::Property,
        .OperandIndex = operand_index,
        .PropertyId   = property_id,
    };
}

scc::ValueExpression scc::encode::Property(std::uint32_t operand_index, OperandProperty property_id)
{
    return
    {
        .Kind         = ExpressionKind::Property,
        .OperandIndex = operand_index,
        .PropertyId   = static_cast<std::uint32_t>(property_id),
    };
}

scc::ValueExpression scc::encode::Unary(ExpressionKind kind, ValueExpression value)
{
    return
    {
        .Kind   = kind,
        .Values = { std::move(value) },
    };
}

scc::ValueExpression scc::encode::Binary(ExpressionKind kind, ValueExpression lhs, ValueExpression rhs)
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

scc::ValueExpression scc::encode::BitwiseAnd(ValueExpression lhs, std::uint64_t rhs)
{
    return Binary(
        ExpressionKind::BitwiseAnd,
        std::move(lhs),
        Constant(rhs)
    );
}

scc::ValueExpression scc::encode::BitwiseOr(ValueExpression lhs, std::uint64_t rhs)
{
    return Binary(
        ExpressionKind::BitwiseOr,
        std::move(lhs),
        Constant(rhs)
    );
}

scc::ValueExpression scc::encode::BitwiseXOr(ValueExpression lhs, std::uint64_t rhs)
{
    return Binary(
        ExpressionKind::BitwiseXOr,
        std::move(lhs),
        Constant(rhs)
    );
}

scc::ValueExpression scc::encode::BitwiseAnd(std::uint64_t lhs, ValueExpression rhs)
{
    return Binary(
        ExpressionKind::BitwiseAnd,
        Constant(lhs),
        std::move(rhs)
    );
}

scc::ValueExpression scc::encode::BitwiseOr(std::uint64_t lhs, ValueExpression rhs)
{
    return Binary(
        ExpressionKind::BitwiseOr,
        Constant(lhs),
        std::move(rhs)
    );
}

scc::ValueExpression scc::encode::BitwiseXOr(std::uint64_t lhs, ValueExpression rhs)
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

scc::ValueExpression scc::encode::ShiftLeft(ValueExpression lhs, std::uint64_t rhs)
{
    return Binary(
        ExpressionKind::ShiftLeft,
        std::move(lhs),
        Constant(rhs)
    );
}

scc::ValueExpression scc::encode::ShiftRight(ValueExpression lhs, std::uint64_t rhs)
{
    return Binary(
        ExpressionKind::ShiftRight,
        std::move(lhs),
        Constant(rhs)
    );
}

scc::ValueExpression scc::encode::ShiftLeft(std::uint64_t lhs, ValueExpression rhs)
{
    return Binary(
        ExpressionKind::ShiftLeft,
        Constant(lhs),
        std::move(rhs)
    );
}

scc::ValueExpression scc::encode::ShiftRight(std::uint64_t lhs, ValueExpression rhs)
{
    return Binary(
        ExpressionKind::ShiftRight,
        Constant(lhs),
        std::move(rhs)
    );
}

scc::ValueExpression scc::encode::BitExtract(ValueExpression value, std::uint32_t bit_offset, std::uint32_t bit_width)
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
    std::uint64_t else_value)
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
    std::uint64_t then_value,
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
    std::uint64_t then_value,
    std::uint64_t else_value)
{
    return
    {
        .Kind       = ExpressionKind::Select,
        .Values     = { Constant(then_value), Constant(else_value) },
        .Conditions = { std::move(condition) },
    };
}

scc::ValueExpression scc::encode::RegisterNumber(std::uint32_t operand_index)
{
    return Property(operand_index, OperandProperty::RegisterNumber);
}

scc::ValueExpression scc::encode::BaseRegister(std::uint32_t operand_index)
{
    return Property(operand_index, OperandProperty::BaseRegister);
}

scc::ValueExpression scc::encode::IndexRegister(std::uint32_t operand_index)
{
    return Property(operand_index, OperandProperty::IndexRegister);
}

scc::ValueExpression scc::encode::Scale(std::uint32_t operand_index)
{
    return Property(operand_index, OperandProperty::Scale);
}

scc::ValueExpression scc::encode::Displacement(std::uint32_t operand_index)
{
    return Property(operand_index, OperandProperty::Displacement);
}

scc::ConditionExpression scc::encode::HasBaseRegister(std::uint32_t operand_index)
{
    return Equal(Property(operand_index, OperandProperty::HasBaseRegister), 1);
}

scc::ConditionExpression scc::encode::HasIndexRegister(std::uint32_t operand_index)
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

scc::ConditionExpression scc::encode::Equal(ValueExpression lhs, ValueExpression rhs)
{
    return
    {
        .Kind   = ConditionKind::Equal,
        .Values = { std::move(lhs), std::move(rhs) },
    };
}

scc::ConditionExpression scc::encode::Equal(std::uint64_t lhs, ValueExpression rhs)
{
    return
    {
        .Kind   = ConditionKind::Equal,
        .Values = { Constant(lhs), std::move(rhs) },
    };
}

scc::ConditionExpression scc::encode::Equal(ValueExpression lhs, std::uint64_t rhs)
{
    return
    {
        .Kind   = ConditionKind::Equal,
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

scc::ConditionExpression scc::encode::Or(ConditionExpression lhs, ConditionExpression rhs)
{
    return
    {
        .Kind       = ConditionKind::Or,
        .Conditions = { std::move(lhs), std::move(rhs) },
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

scc::ConditionExpression scc::encode::FitsUnsigned(ValueExpression value, std::uint32_t bit_width)
{
    return
    {
        .Kind     = ConditionKind::FitsUnsigned,
        .BitWidth = bit_width,
        .Values   = { std::move(value) },
    };
}

scc::ConditionExpression scc::encode::FitsSigned(ValueExpression value, std::uint32_t bit_width)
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

scc::EncodingNode scc::encode::Emit(std::uint32_t bit_width, ValueExpression value, std::vector<BitMapping> mappings)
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

scc::EncodingNode scc::encode::Emit(std::uint32_t bit_width, std::uint64_t value, std::vector<BitMapping> mappings)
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
