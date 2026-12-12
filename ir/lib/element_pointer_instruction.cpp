#include <scc/ir/constant.hpp>
#include <scc/ir/instruction.hpp>
#include <scc/ir/type.hpp>

#include <scc/assert.hpp>

#include <ostream>

scc::ir::ElementPointerInstruction::ElementPointerInstruction(
    const Type *type,
    Block *block,
    std::string name,
    const Type *element_type,
    Value *pointer,
    std::vector<Value *> indices)
    : Instruction(type, block, std::move(name)),
      m_ElementType(element_type),
      m_Pointer(pointer),
      m_Indices(std::move(indices))
{
    m_Pointer->Use(this);

    for (auto *index : m_Indices)
        index->Use(this);
}

scc::ir::ElementPointerInstruction::~ElementPointerInstruction()
{
    DropAll();
}

void scc::ir::ElementPointerInstruction::DropAll()
{
    if (m_Pointer)
    {
        m_Pointer->Drop(this);
        m_Pointer = {};
    }

    for (auto &index : m_Indices)
        if (index)
        {
            index->Drop(this);
            index = {};
        }

    m_Indices.clear();
}

void scc::ir::ElementPointerInstruction::Replace(Value *value, Value *with)
{
    if (m_Pointer == value)
    {
        value->Drop(this);
        if (with)
            with->Use(this);

        m_Pointer = with;
    }

    for (auto &index : m_Indices)
        if (index == value)
        {
            value->Drop(this);
            if (with)
                with->Use(this);

            index = with;
        }
}

std::ostream &scc::ir::ElementPointerInstruction::Print(std::ostream &stream) const
{
    if (IsUsed())
        stream << '%' << m_Name << " = ";

    m_Pointer->PrintOperand(m_ElementType->Print(stream << "element ") << " ", false);

    for (const auto *index : m_Indices)
        index->PrintOperand(stream << ", ", false);

    return stream;
}

std::ostream &scc::ir::ElementPointerInstruction::PrintAssembly(std::ostream &stream, LoweringContext &context) const
{
    Error("TODO");
}

const scc::ir::Type *scc::ir::ElementPointerInstruction::GetElementType() const
{
    return m_ElementType;
}

scc::ir::Value *scc::ir::ElementPointerInstruction::GetPointer() const
{
    return m_Pointer;
}

size_t scc::ir::ElementPointerInstruction::GetIndexCount() const
{
    return m_Indices.size();
}

scc::ir::Value *scc::ir::ElementPointerInstruction::GetIndex(const std::size_t index) const
{
    return m_Indices[index];
}

bool scc::ir::ElementPointerInstruction::IsZeroOffset() const
{
    for (const auto *index : m_Indices)
    {
        const auto *constant_index = dynamic_cast<const ConstantInt *>(index);
        if (!constant_index)
            return false;
        if (constant_index->GetValue())
            return false;
    }
    return true;
}
