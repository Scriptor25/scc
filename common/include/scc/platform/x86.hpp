#pragma once

#include <scc/target.hpp>

#include <toolkit/result.hxx>

namespace scc::platform::x86
{
    toolkit::result<IntermediateRepresentation> CreateIntermediateRepresentation(const Options &options);
    toolkit::result<InstructionSetArchitecture> CreateInstructionSetArchitecture(const Options &options);
}
