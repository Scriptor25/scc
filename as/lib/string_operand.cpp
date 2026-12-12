#include <scc/as/operand.hpp>

#include <scc/assert.hpp>

#include <ostream>

scc::as::StringOperand::StringOperand(const Platform &platform, std::string value)
    : Operand(platform),
      m_Value(std::move(value))
{
}

bool scc::as::StringOperand::Matches(const platform::OperandConstraint &) const
{
    return false;
}

scc::EncodingInput::Operand scc::as::StringOperand::Generate(
    const Fragment *user,
    std::size_t offset,
    SymbolTable &symbol_table,
    FixupTable &fixup_table) const
{
    Error("operand is not inline");
}

std::ostream &scc::as::StringOperand::Print(std::ostream &stream) const
{
    return PrintSelector(stream) << '"' << m_Value << '"';
}

const std::string &scc::as::StringOperand::GetValue() const
{
    return m_Value;
}
