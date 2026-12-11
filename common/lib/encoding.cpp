#include <scc/encoding.hpp>

scc::ValueExpression scc::encode::Constant(std::uint64_t value)
{
    return
    {
        .Kind = ExpressionKind::Constant,
        .Constant = value,
    };
}

scc::ValueExpression scc::encode::Operand(std::uint32_t index)
{
    return
    {
        .Kind = ExpressionKind::Operand,
        .OperandIndex = index,
    };
}

scc::ValueExpression scc::encode::Property(std::uint32_t operand_index, std::uint32_t property_id)
{
    return
    {
        .Kind = ExpressionKind::Property,
        .OperandIndex = operand_index,
        .PropertyId = property_id,
    };
}

scc::ValueExpression scc::encode::Property(std::uint32_t operand_index, OperandProperty property_id)
{
    return
    {
        .Kind = ExpressionKind::Property,
        .OperandIndex = operand_index,
        .PropertyId = static_cast<std::uint32_t>(property_id),
    };
}

scc::ValueExpression scc::encode::Unary(ExpressionKind kind, ValueExpression value)
{
    return
    {
        .Kind = kind,
        .Values = { std::move(value) },
    };
}

scc::ValueExpression scc::encode::Binary(ExpressionKind kind, ValueExpression lhs, ValueExpression rhs)
{
    return
    {
        .Kind = kind,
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
        .Kind = ExpressionKind::BitExtract,
        .BitOffset = bit_offset,
        .BitWidth = bit_width,
        .Values = { std::move(value) },
    };
}

scc::ValueExpression scc::encode::Select(ConditionExpression condition, ValueExpression then_value, ValueExpression else_value)
{
    return
    {
        .Kind = ExpressionKind::Select,
        .Values = { std::move(then_value), std::move(else_value) },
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
        .Kind = ConditionKind::Equal,
        .Values = { std::move(lhs), std::move(rhs) },
    };
}

scc::ConditionExpression scc::encode::Equal(std::uint64_t lhs, ValueExpression rhs)
{
    return
    {
        .Kind = ConditionKind::Equal,
        .Values = { Constant(lhs), std::move(rhs) },
    };
}

scc::ConditionExpression scc::encode::Equal(ValueExpression lhs, std::uint64_t rhs)
{
    return
    {
        .Kind = ConditionKind::Equal,
        .Values = { std::move(lhs), Constant(rhs) },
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
            .Value = std::move(value),
            .Mappings = std::move(mappings),
        },
    };
}

namespace
{
    using namespace scc;
    using namespace scc::encode;

    // addi = +32 = 0x13 | (%0:code << 7) | (0 << 12) | (%1:code << 15) | (%2 << 20)
    auto riscv_addi = Emit(
        32,
        BitwiseOr(
            0x13,
            BitwiseOr(
                ShiftLeft(
                    RegisterNumber(0),
                    7
                ),
                BitwiseOr(
                    ShiftLeft(
                        Constant(0),
                        12
                    ),
                    BitwiseOr(
                        ShiftLeft(
                            RegisterNumber(1),
                            15
                        ),
                        ShiftLeft(
                            Operand(2),
                            20
                        )
                    )
                )
            )
        )
    );

    // beq = +32 = 0x63 | ((%0:code & 31) << 15) | ((%1:code & 31) << 20) | (%2[12] << 31) | (%2[5:10] << 25) | (%2[1:4] << 8) | (%2[11] << 7)
    auto riscv_beq = Emit(
        32,
        BitwiseOr(
            0x63,
            BitwiseOr(
                ShiftLeft(
                    RegisterNumber(0),
                    15
                ),
                BitwiseOr(
                    ShiftLeft(
                        RegisterNumber(1),
                        20
                    ),
                    BitwiseOr(
                        ShiftLeft(
                            BitExtract(Operand(2), 12, 1),
                            31
                        ),
                        BitwiseOr(
                            ShiftLeft(
                                BitExtract(Operand(2), 5, 6),
                                25
                            ),
                            BitwiseOr(
                                ShiftLeft(
                                    BitExtract(Operand(2), 1, 4),
                                    8
                                ),
                                ShiftLeft(
                                    BitExtract(Operand(2), 11, 1),
                                    7
                                )
                            )
                        )
                    )
                )
            )
        )
    );

    // @rex = 0x48 | (%0:code[3] << 2) | (%1:base[3] << 0)
    auto x86_rex = BitwiseOr(
        0x48,
        BitwiseOr(
            ShiftLeft(
                BitExtract(
                    RegisterNumber(0),
                    3,
                    1
                ),
                2
            ),
            BitExtract(
                BaseRegister(1),
                3,
                1
            )
        )
    );

    // @modrm = 0x80 | ((%0:code & 0x7) << 3) | ((%1:base & 0x7) << 0)
    auto x86_modrm = BitwiseOr(
        0x80,
        BitwiseOr(
            ShiftLeft(
                BitwiseAnd(
                    RegisterNumber(0),
                    0x7
                ),
                3
            ),
            BitwiseAnd(
                BaseRegister(1),
                0x7
            )
        )
    );

    // @sib_required = (%1:base & 0x7) == 4
    auto x86_sib_required = Equal(
        BitwiseAnd(
            BaseRegister(1),
            0x7
        ),
        4
    );

    // mov = [
    //   +8 = @rex;
    //   +8 = 0x8B;
    //   {
    //     @sib_required : [
    //       +8 = 0x84 | ((%0:code & 0x7) << 3);
    //       +8 = 0x20 | ((%1:base & 0x7) << 0);
    //     ];
    //     always : [ +8 = @modrm ];
    //   };
    //   +32 = %1:disp;
    // ];
    auto x86_mov_r_m = Sequence({
        Emit(8, x86_rex),
        Emit(8, Constant(0x8B)),

        Choice({
            {
                .Condition = x86_sib_required,
                .Nodes = {
                    Emit(
                        8,
                        BitwiseOr(
                            0x84,
                            ShiftLeft(
                                BitwiseAnd(
                                    RegisterNumber(0),
                                    0x7
                                ),
                                3
                            )
                        )
                    ),
                    Emit(
                        8,
                        BitwiseOr(
                            0x20,
                            BitwiseAnd(
                                BaseRegister(1),
                                0x7
                            )
                        )
                    ),
                },
            },
            {
                .Condition = Always(),
                .Nodes = {
                    Emit(8, x86_modrm),
                },
            },
        }),

        Emit(32, Displacement(1)),
    });
}
