#pragma once

#include <cstdio>
#include <string>
#include <vector>

namespace sht {

enum class ValidationSeverity {
    Info,
    Warning,
    Error,
};

enum class ValidationStatus {
    Passed,
    Warning,
    Failed,
};

struct ValidationIssue {
    std::string code;
    std::string component;
    ValidationStatus status{ValidationStatus::Passed};
    ValidationSeverity severity{ValidationSeverity::Info};
    std::string summary;
    std::string detail;
    std::string remediation;

    [[nodiscard]] bool isBlocking() const noexcept {
        return status == ValidationStatus::Failed || severity == ValidationSeverity::Error;
    }
};

struct ValidationReport {
    std::vector<ValidationIssue> issues;

    void add(const ValidationIssue& issue) {
        issues.push_back(issue);
    }

    [[nodiscard]] bool hasBlockingIssues() const noexcept {
        for (const auto& issue : issues) {
            if (issue.isBlocking()) {
                return true;
            }
        }
        return false;
    }
};

inline const char* toString(ValidationSeverity severity) noexcept {
    switch (severity) {
        case ValidationSeverity::Info:    return "info";
        case ValidationSeverity::Warning: return "warning";
        case ValidationSeverity::Error:   return "error";
    }
    return "unknown";
}

inline const char* toString(ValidationStatus status) noexcept {
    switch (status) {
        case ValidationStatus::Passed:  return "ok";
        case ValidationStatus::Warning: return "warn";
        case ValidationStatus::Failed:  return "fail";
    }
    return "unknown";
}

inline void appendValidationReport(ValidationReport& target, const ValidationReport& source) {
    target.issues.insert(target.issues.end(), source.issues.begin(), source.issues.end());
}

inline void printValidationReport(const ValidationReport& report, FILE* stream = stderr) {
    for (const auto& issue : report.issues) {
        std::fprintf(stream,
                     "[validation][%s][%s] %s: %s\n",
                     toString(issue.status),
                     issue.component.empty() ? "general" : issue.component.c_str(),
                     issue.code.empty() ? "unnamed-check" : issue.code.c_str(),
                     issue.summary.c_str());

        if (!issue.detail.empty()) {
            std::fprintf(stream, "  detail: %s\n", issue.detail.c_str());
        }
        if (!issue.remediation.empty()) {
            std::fprintf(stream, "  fix:    %s\n", issue.remediation.c_str());
        }
    }
}

} // namespace sht
