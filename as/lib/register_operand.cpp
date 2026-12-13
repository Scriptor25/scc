#include <scc/as/operand.hpp>

#include <scc/platform.hpp>
#include <scc/register.hpp>

#include <ostream>

scc::as::RegisterOperand::RegisterOperand(const Platform &platform, const Register register_)
    : Operand(platform),
      m_Register(register_)
{
}

bool scc::as::RegisterOperand::Matches(const platform::OperandConstraint &constraint) const
{
    const auto &view = m_Platform.ISA.RegisterViews.at(m_Register);
    const auto &descriptor = m_Platform.ISA.Registers.at(view.Code);

    return constraint.Kind == platform::OperandKind::Register
           && (constraint.Name == Register::UNDEF || constraint.Name == m_Register)
           && constraint.Class == descriptor.Class
           && constraint.BitWidth == view.BitWidth;
}

scc::encode::EncodingInput::Operand scc::as::RegisterOperand::Generate(
    const Fragment *,
    std::size_t,
    SymbolTable &,
    FixupTable &) const
{
    const auto &view = m_Platform.ISA.RegisterViews.at(m_Register);

    return
    {
        .Value      = view.Code,
        .Properties = {},
    };
}

std::ostream &scc::as::RegisterOperand::Print(std::ostream &stream) const
{
    return PrintSelector(stream) << '%' << m_Platform.ISA.RegisterViews.at(m_Register).CanonicalName();
}

scc::Register scc::as::RegisterOperand::GetRegister() const
{
    return m_Register;
}
