#include <ast/node.h>
#include <ast/type.h>

#include <algorithm>

bool TypeStruct::HoldsCollection(const StructTable &structs) const {
  const auto &fields = structs.at(Name)->FieldTypes;
  return std::any_of(fields.begin(), fields.end(), [&](const auto &field) {
    return field->HoldsCollection(structs);
  });
}
