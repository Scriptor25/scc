#include <scc/as/operand.hpp>

scc::as::ImmediateOperand::ImmediateOperand(const Platform &platform, const Immediate value)
    : Operand(platform),
      m_Value(value)
{
}

scc::as::Immediate scc::as::ImmediateOperand::GetImmediate() const
{
    return m_Value;
}

bool scc::as::ImmediateOperand::Matches(const platform::OperandConstraint &constraint) const
{
    return constraint.Kind == platform::OperandKind::Immediate;
}

scc::EncodingInput::Operand scc::as::ImmediateOperand::Generate(
    const Fragment *user,
    std::size_t offset,
    SymbolTable &symbol_table,
    FixupTable &fixup_table) const
{
    return
    {
        .Value      = m_Value,
        .Properties = {},
    };
}

std::ostream &scc::as::ImmediateOperand::Print(std::ostream &stream) const
{
    return PrintSelector(stream) << "$0x" << std::hex << m_Value;
}

scc::as::Immediate scc::as::ImmediateOperand::GetValue() const
{
    return m_Value;
}
