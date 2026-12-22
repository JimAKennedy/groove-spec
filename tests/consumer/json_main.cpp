// SPDX-License-Identifier: Apache-2.0
#include <groovespec/document.h>

#include <variant>

int main() {
    auto r = groovespec::read(R"({"schemaVersion": 1, "ensemble": {"lanes": {}}, "statements": []})");
    return std::holds_alternative<groovespec::Document>(r) ? 0 : 1;
}
