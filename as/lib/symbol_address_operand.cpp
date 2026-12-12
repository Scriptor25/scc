#include <scc/as/fragment.hpp>
#include <scc/as/operand.hpp>
#include <scc/as/symbol.hpp>

scc::as::SymbolAddressOperand::SymbolAddressOperand(const Platform &platform, Symbol *symbol)
    : Operand(platform),
      m_Symbol(symbol)
{
}

scc::as::Immediate scc::as::SymbolAddressOperand::GetImmediate() const
{
    return m_Symbol->GetAddress();
}

bool scc::as::SymbolAddressOperand::Matches(const platform::OperandConstraint &constraint) const
{
    return constraint.Kind == platform::OperandKind::Immediate;
}

scc::EncodingInput::Operand scc::as::SymbolAddressOperand::Generate() const
{
    return
    {
        .Value      = m_Symbol->GetAddress(),
        .Properties = {},
    };
}

std::ostream &scc::as::SymbolAddressOperand::Print(std::ostream &stream) const
{
    return PrintSelector(stream) << '$' << m_Symbol->GetName();
}

scc::as::Symbol *scc::as::SymbolAddressOperand::GetSymbol() const
{
    return m_Symbol;
}
