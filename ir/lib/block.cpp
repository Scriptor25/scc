#include <scc/ir/block.hpp>
#include <scc/ir/empty_value.hpp>
#include <scc/ir/function.hpp>
#include <scc/ir/instruction.hpp>

#include <scc/assert.hpp>

#include <ostream>
#include <ranges>

scc::ir::Block::const_iterator::const_iterator(const std::vector<std::unique_ptr<Instruction>>::const_iterator base)
    : base(base)
{
}

bool scc::ir::Block::const_iterator::operator==(const const_iterator &other) const
{
    return base == other.base;
}

bool scc::ir::Block::const_iterator::operator!=(const const_iterator &other) const
{
    return base != other.base;
}

scc::ir::Instruction *scc::ir::Block::const_iterator::operator*() const
{
    return base->get();
}

scc::ir::Instruction *scc::ir::Block::const_iterator::operator->() const
{
    return base->get();
}

scc::ir::Block::const_iterator &scc::ir::Block::const_iterator::operator++()
{
    ++base;
    return *this;
}

scc::ir::Block::Block(std::string name, Function *function)
    : Value({}),
      m_Name(std::move(name)),
      m_Function(function)
{
}

void scc::ir::Block::DropAll()
{
    for (auto &instruction : m_Instructions)
    {
        instruction->ReplaceWith({});
        instruction->DropAll();
        instruction.reset();
    }

    m_Instructions.clear();
}

void scc::ir::Block::SetName(std::string name)
{
    m_Name = std::move(name);
}

const std::string &scc::ir::Block::GetName() const
{
    return m_Name;
}

std::ostream &scc::ir::Block::Print(std::ostream &stream) const
{
    stream << '.' << m_Name << ':';

    if (auto predecessors = GetPredecessors(); !predecessors.empty())
    {
        stream << " ; ";
        for (auto i = predecessors.begin(); i != predecessors.end(); ++i)
        {
            if (i != predecessors.begin())
                stream << ", ";
            stream << (*i)->GetName();
        }
    }

    for (auto &instruction : m_Instructions)
        instruction->Print(stream << std::endl << "    ");

    return stream;
}

std::ostream &scc::ir::Block::PrintOperand(std::ostream &stream, bool print_type) const
{
    return stream << '.' << m_Name;
}

std::ostream &scc::ir::Block::PrintAssembly(std::ostream &stream, LoweringContext &context) const
{
    Error("TODO");
}

std::ostream &scc::ir::Block::PrintOperandAssembly(
    std::ostream &stream,
    LoweringContext &context,
    const bool address) const
{
    Error("TODO");
}

scc::ir::Function *scc::ir::Block::GetFunction() const
{
    return m_Function;
}

size_t scc::ir::Block::GetInstructionCount() const
{
    return m_Instructions.size();
}

scc::ir::Instruction *scc::ir::Block::GetInstruction(const std::size_t index) const
{
    AssertInBounds(index, m_Instructions.size());

    return m_Instructions[index].get();
}

scc::ir::Instruction *scc::ir::Block::Insert(std::unique_ptr<Instruction> instruction)
{
    Assert(!!instruction, "instruction must not be null");

    auto *ptr = instruction.get();

    SubstituteNamed(ptr);

    m_Instructions.push_back(std::move(instruction));

    return ptr;
}

scc::ir::Instruction *scc::ir::Block::InsertBefore(std::unique_ptr<Instruction> instruction, Instruction *before)
{
    Assert(!!instruction, "instruction must not be null");
    Assert(!!before, "before must not be null");

    auto *ptr = instruction.get();

    SubstituteNamed(ptr);

    auto inserted = false;
    for (auto it = m_Instructions.begin(); it != m_Instructions.end(); ++it)
        if (it->get() == before)
        {
            m_Instructions.insert(it, std::move(instruction));
            inserted = true;
            break;
        }

    Assert(inserted, "before is not in instruction list");

    return ptr;
}

scc::ir::Instruction *scc::ir::Block::InsertBegin(std::unique_ptr<Instruction> instruction)
{
    Assert(!!instruction, "instruction must not be null");

    auto *ptr = instruction.get();

    SubstituteNamed(ptr);

    m_Instructions.insert(m_Instructions.begin(), std::move(instruction));

    return ptr;
}

void scc::ir::Block::SubstituteNamed(Instruction *instruction) const
{
    if (auto &name = instruction->GetName(); !name.empty())
        if (auto *value = m_Function->FindValue(name))
        {
            auto *empty = dynamic_cast<EmptyValue *>(value);
            Assert(empty, "value %{} does already exist and is not empty", name);

            empty->ReplaceWith(instruction);
        }
}

void scc::ir::Block::Erase(const Instruction *instruction)
{
    Assert(instruction, "instruction must not be null");

    for (auto it = m_Instructions.begin(); it != m_Instructions.end(); ++it)
        if (it->get() == instruction)
        {
            m_Instructions.erase(it);
            return;
        }

    Error("cannot erase instruction because block does not own it");
}

scc::ir::Value *scc::ir::Block::CreateEmpty(const Type *type, std::string name) const
{
    return m_Function->CreateEmpty(type, std::move(name));
}

scc::ir::Value *scc::ir::Block::FindValue(const std::string &name) const
{
    for (auto &instruction : m_Instructions)
        if (instruction->GetName() == name)
            return instruction.get();

    return {};
}

scc::ir::Instruction *scc::ir::Block::GetTerminator() const
{
    for (auto &instruction : m_Instructions)
        if (instruction->IsTerminator())
            return instruction.get();

    return {};
}

std::unordered_set<scc::ir::Block *> scc::ir::Block::GetPredecessors() const
{
    return m_Function->GetPredecessors(this);
}

std::unordered_set<scc::ir::Block *> scc::ir::Block::GetSuccessors() const
{
    if (const auto *terminator = GetTerminator())
    {
        std::unordered_set<Block *> successors;

        for (size_t i = 0; i < terminator->GetSuccessorCount(); ++i)
            successors.insert(terminator->GetSuccessor(i));

        return successors;
    }

    return {};
}

std::string scc::ir::Block::GenerateValueName() const
{
    return m_Function->GenerateName();
}

scc::ir::Instruction *scc::ir::Block::GetAfterAllocations() const
{
    for (auto it = m_Instructions.begin(); it != m_Instructions.end(); ++it)
        if (dynamic_cast<AllocInstruction *>(it->get()))
        {
            if (const auto next = it + 1; next != m_Instructions.end())
            {
                if (dynamic_cast<AllocInstruction *>(next->get()))
                    continue;
                return next->get();
            }
            break;
        }
    return nullptr;
}

void scc::ir::Block::FindPromotableAllocInstructions(std::unordered_set<AllocInstruction *> &promotable) const
{
    for (const auto &instruction : m_Instructions)
        if (auto *alloc = dynamic_cast<AllocInstruction *>(instruction.get()))
            if (alloc->IsPromotable())
                promotable.insert(alloc);
}

void scc::ir::Block::NormalizeElementPointers()
{
    std::vector<Instruction *> erase;

    for (const auto &instruction : m_Instructions)
        if (auto *element = dynamic_cast<ElementPointerInstruction *>(instruction.get()))
            if (element->IsZeroOffset())
            {
                element->ReplaceWith(element->GetPointer());
                erase.push_back(element);
            }

    for (const auto *instruction : erase)
        Erase(instruction);
}

scc::ir::Block::const_iterator scc::ir::Block::begin() const
{
    return { m_Instructions.begin() };
}

scc::ir::Block::const_iterator scc::ir::Block::end() const
{
    return { m_Instructions.end() };
}
