#pragma once

#include <cstdio>
#include <string>
#include <vector>

namespace usa {

enum class ContractRequirement {
    Required,
    Optional,
    Prepared,
    Ignored,
    Inconsistent,
};

struct RuntimeContractItem {
    std::string key;
    ContractRequirement requirement;
    std::string owner;
    std::string behavior;
    std::string notes;
};

[[nodiscard]] const std::vector<RuntimeContractItem>& runtimeContract();
void printRuntimeContract(FILE* stream = stdout);

} // namespace usa
