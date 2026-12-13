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

scc::encode::EncodingInput::Operand scc::as::SymbolAddressOperand::Generate(
    const Fragment *user,
    const std::size_t offset,
    SymbolTable &symbol_table,
    FixupTable &fixup_table) const
{
    std::uint64_t address;
    if (const auto it = symbol_table.find(m_Symbol); it != symbol_table.end())
        address = it->second;
    else if (m_Symbol->IsImmediate())
    {
        address = m_Symbol->GetAddress();
        symbol_table.insert({ m_Symbol, address });
    }
    else
    {
        address = {};
        fixup_table[m_Symbol].push_back({ .User = user, .Offset = offset });
    }

    return
    {
        .Value      = address,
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
