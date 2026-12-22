#pragma once

#include <iosfwd>
#include <string>

namespace BNM { struct Class; }

namespace output {

std::string TypeName(const BNM::Class& type);
void WriteTypeHeader(std::ostream& out, const BNM::Class& type, const std::string& indent,
                     bool nested, bool valueType);
void WriteFields(std::ostream& out, const BNM::Class& type, const std::string& indent);

}  // namespace output
