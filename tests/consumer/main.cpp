// SPDX-License-Identifier: Apache-2.0
#include <groovespec/pattern.h>

int main() {
    const groovespec::Pattern p = groovespec::Pattern::euclid(3, 8);
    return p.op() == groovespec::Pattern::Op::Euclid ? 0 : 1;
}
