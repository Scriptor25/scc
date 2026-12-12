#include <scc/as/fragment.hpp>
#include <scc/as/operand.hpp>
#include <scc/as/symbol.hpp>

scc::as::SymbolOperand::SymbolOperand(const Platform &platform, Symbol *symbol)
    : Operand(platform),
      m_Symbol(symbol)
{
}

bool scc::as::SymbolOperand::Matches(const platform::OperandConstraint &constraint) const
{
    return constraint.Kind == platform::OperandKind::Memory;
}

scc::EncodingInput::Operand scc::as::SymbolOperand::Generate() const
{
    return
    {
        .Value      = {},
        .Properties = {
            {
                static_cast<std::uint32_t>(OperandProperty::HasBaseRegister),
                UINT64_C(0),
            },
            {
                static_cast<std::uint32_t>(OperandProperty::HasIndexRegister),
                UINT64_C(0),
            },
            {
                static_cast<std::uint32_t>(OperandProperty::BaseRegister),
                base_register,
            },
            {
                static_cast<std::uint32_t>(OperandProperty::IndexRegister),
                index_register,
            },
            {
                static_cast<std::uint32_t>(OperandProperty::Scale),
                static_cast<std::uint64_t>(m_Scale),
            },
            {
                static_cast<std::uint32_t>(OperandProperty::Displacement),
                static_cast<std::uint64_t>(m_Displacement),
            },
        },
    };
}

std::ostream &scc::as::SymbolOperand::Print(std::ostream &stream) const
{
    return PrintSelector(stream) << m_Symbol->GetName();
}

scc::as::Symbol *scc::as::SymbolOperand::GetSymbol() const
{
    return m_Symbol;
}
